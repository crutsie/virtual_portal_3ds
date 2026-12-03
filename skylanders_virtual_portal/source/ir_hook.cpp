#include "ir_hook.hpp"
#include <CTRPluginFramework.hpp>
#include <cstdio>
#include <cstring>
#include <vector>

namespace SkylandersPortal {

using namespace CTRPluginFramework;

static IrHookManager* g_ActiveManager = nullptr;
static PortalEngine* g_Engine = nullptr;
static IrHookDiagnostics* g_Diag = nullptr;
static std::vector<Hook> g_SvcHooks;

// Cola simple de respuesta lógica de 32 bytes para entregar al siguiente Recv IR.
static std::array<u8, PORTAL_PACKET_SIZE> g_PendingResponse{};
static bool g_HasPendingResponse = false;

static void AppendTraceLog(const char* tag, const u8* data, u32 size) {
    if (!g_Diag || !g_Diag->traceToSd) return;
    File logFile;
    if (File::Open(logFile, "/3ds/Skylanders/ir_trace.log", File::WRITE | File::CREATE | File::APPEND) == 0) {
        std::string line = std::string(tag) + " (" + std::to_string(size) + "B): ";
        u32 limit = size > 48 ? 48 : size;
        char hex[4];
        for (u32 i = 0; i < limit; ++i) {
            std::snprintf(hex, sizeof(hex), "%02X ", data[i]);
            line += hex;
        }
        line += "\n";
        logFile.Write(line.data(), line.size());
        logFile.Close();
    }
}

// Callback que reemplaza a los stubs de svcSendSyncRequest en el proceso del juego.
// NOTA TÉCNICA:
// En Nintendo 3DS los juegos enlazan estáticamente nn::ir, por lo que no existen símbolos
// dinámicos como nsyshid.rpl en Wii U. Aquí inspeccionamos los comandos IPC antes de
// pasarlos al kernel mediante HookContext::GetCurrent().OriginalFunction.
static Result HookedSvcSendSyncRequest(Handle session) {
    u32* cmdbuf = getThreadCommandBuffer();
    const u32 header = cmdbuf[0];

    // 1) Interceptar srv:GetServiceHandle (0x00050100) para detectar apertura de "ir:u" o "ir:USER"
    if (header == 0x00050100) {
        char svcName[9]{};
        std::memcpy(svcName, &cmdbuf[1], 8);

        Result res = HookContext::GetCurrent().OriginalFunction<Result>(session);
        if (R_SUCCEEDED(res)) {
            if (std::strcmp(svcName, "ir:u") == 0) {
                g_Diag->detectedService = IrServiceKind::IrU;
                g_Diag->trackedIrHandle = cmdbuf[3];
            } else if (std::strcmp(svcName, "ir:USER") == 0) {
                g_Diag->detectedService = IrServiceKind::IrUser;
                g_Diag->trackedIrHandle = cmdbuf[3];
            }
        }
        return res;
    }

    // 2) Interceptar tráfico sobre el handle IR activo cuando Virtual Portal está ON
    if (g_Engine && g_Engine->IsEnabled() && g_Diag->trackedIrHandle != 0 && session == g_Diag->trackedIrHandle) {
        if (g_Diag->detectedService == IrServiceKind::IrU) {
            // Comandos principales de ir:u (3dbrew):
            // 0x00010000 = IRU:Initialize
            // 0x00030042 = IRU:StartSendTransfer (cmdbuf[1]=size, cmdbuf[3]=ptr)
            // 0x00050082 = IRU:StartRecvTransfer (cmdbuf[1]=size, cmdbuf[2]=flags, cmdbuf[4]=ptr)
            const u16 cmdId = static_cast<u16>(header >> 16);
            if (cmdId == 0x0003) {
                u32 size = cmdbuf[1];
                const u8* txPtr = reinterpret_cast<const u8*>(cmdbuf[3]);
                g_Diag->txPacketsSeen++;
                if (txPtr && size > 0) {
                    AppendTraceLog("IRU_TX", txPtr, size);
                    // TODO (Hardware Verification): Verificar el byte de sincronización/CRC IrDA-SIR
                    // específico de cada título (Spyro's Adventure vs Giants vs SuperChargers).
                    // Si el payload contiene un comando de 32 bytes ('R','A','S','Q','W'), procesarlo:
                    if (size >= PORTAL_PACKET_SIZE) {
                        g_HasPendingResponse = g_Engine->HandleCommandPacket(txPtr, g_PendingResponse);
                    }
                }
                cmdbuf[0] = IPC_MakeHeader(0x0003, 1, 0);
                cmdbuf[1] = 0; // Result OK
                return 0;
            }
            if (cmdId == 0x0005) {
                u32 size = cmdbuf[1];
                u8* rxPtr = reinterpret_cast<u8*>(cmdbuf[4]);
                if (rxPtr && size >= PORTAL_PACKET_SIZE) {
                    if (!g_HasPendingResponse) {
                        g_Engine->BuildStatusPacket(g_PendingResponse);
                    }
                    std::memcpy(rxPtr, g_PendingResponse.data(), PORTAL_PACKET_SIZE);
                    AppendTraceLog("IRU_RX", rxPtr, PORTAL_PACKET_SIZE);
                    g_HasPendingResponse = false;
                    g_Diag->rxPacketsServed++;
                }
                cmdbuf[0] = IPC_MakeHeader(0x0005, 2, 0);
                cmdbuf[1] = 0;
                cmdbuf[2] = PORTAL_PACKET_SIZE;
                return 0;
            }
        } else if (g_Diag->detectedService == IrServiceKind::IrUser) {
            // Comandos principales de ir:USER (3dbrew):
            // 0x000A0000 = GetReceiveEvent
            // 0x000D0042 = SendIrNop (cmdbuf[1]=size, cmdbuf[3]=ptr)
            const u16 cmdId = static_cast<u16>(header >> 16);
            if (cmdId == 0x000A && g_Diag->virtualRecvEvent != 0) {
                cmdbuf[0] = IPC_MakeHeader(0x000A, 1, 2);
                cmdbuf[1] = 0;
                cmdbuf[2] = IPC_Desc_MoveHandles(1);
                cmdbuf[3] = g_Diag->virtualRecvEvent;
                return 0;
            }
            if (cmdId == 0x000D) {
                u32 size = cmdbuf[1];
                const u8* txPtr = reinterpret_cast<const u8*>(cmdbuf[3]);
                g_Diag->txPacketsSeen++;
                if (txPtr && size > 0) {
                    AppendTraceLog("IRUSER_TX", txPtr, size);
                    // TODO (Hardware Verification): Desempaquetar trama IrNop (0xA5 + header + CRC8)
                    // y escribir la respuesta en la memoria compartida mapeada por InitializeIrNopShared (0x00180182),
                    // señalando después g_Diag->virtualRecvEvent con svcSignalEvent().
                    if (size >= PORTAL_PACKET_SIZE) {
                        g_HasPendingResponse = g_Engine->HandleCommandPacket(txPtr, g_PendingResponse);
                    }
                }
                if (g_Diag->virtualRecvEvent != 0) {
                    svcSignalEvent(g_Diag->virtualRecvEvent);
                }
                cmdbuf[0] = IPC_MakeHeader(0x000D, 1, 0);
                cmdbuf[1] = 0;
                return 0;
            }
        }
    }

    return HookContext::GetCurrent().OriginalFunction<Result>(session);
}

IrHookManager::IrHookManager(PortalEngine& engine) : _engine(engine) {
    g_ActiveManager = this;
    g_Engine = &engine;
    g_Diag = &_diag;
}

IrHookManager::~IrHookManager() {
    Uninstall();
    if (g_ActiveManager == this) {
        g_ActiveManager = nullptr;
        g_Engine = nullptr;
        g_Diag = nullptr;
    }
}

bool IrHookManager::Install() {
    _diag.hooksInstalled = false;
    _diag.svcStubsPatched = 0;

    return false;
}
    if (_diag.hooksInstalled) return true;

    svcCreateEvent(&_diag.virtualRecvEvent, RESET_ONESHOT);

    // Escanear páginas ejecutables de .text a partir de 0x00100000 en busca del stub ARM:
    // svc 0x32 (0xEF000032) seguido de bx lr (0xE12FFF1E)
    u32 cursor = 0x00100000;
    MemInfo memInfo{};
    PageInfo pageInfo{};

    while (cursor < 0x04000000) {
        if (R_FAILED(svcQueryMemory(&memInfo, &pageInfo, cursor))) {
            break;
        }
        if (memInfo.state != MEMSTATE_FREE && (memInfo.perm & MEMPERM_EXECUTE)) {
            u32 start = memInfo.base_addr;
            u32 end = memInfo.base_addr + memInfo.size;
            for (u32 addr = start; addr + 8 <= end; addr += 4) {
                u32 inst0 = 0;
                u32 inst1 = 0;
                if (Process::Read32(addr, inst0) && Process::Read32(addr + 4, inst1)) {
                    if (inst0 == 0xEF000032 && inst1 == 0xE12FFF1E) {
                        Hook hook;
                        hook.InitializeForMitm(addr, reinterpret_cast<u32>(HookedSvcSendSyncRequest));
                        hook.Enable();
                        g_SvcHooks.push_back(hook);
                        _diag.svcStubsPatched++;
                    }
                }
            }
        }
        u32 nextAddr = memInfo.base_addr + memInfo.size;
        if (nextAddr <= cursor) break;
        cursor = nextAddr;
    }

    _diag.hooksInstalled = (_diag.svcStubsPatched > 0);
    return _diag.hooksInstalled;
}

void IrHookManager::Uninstall() {
    for (auto& h : g_SvcHooks) {
        h.Disable();
    }
    g_SvcHooks.clear();
    if (_diag.virtualRecvEvent != 0) {
        svcCloseHandle(_diag.virtualRecvEvent);
        _diag.virtualRecvEvent = 0;
    }
    _diag.hooksInstalled = false;
    _diag.svcStubsPatched = 0;
}

void IrHookManager::SetTraceEnabled(bool enabled) {
    _diag.traceToSd = enabled;
}

} // namespace SkylandersPortal
