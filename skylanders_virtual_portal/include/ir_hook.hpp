#pragma once
#include "portal_engine.hpp"

namespace SkylandersPortal {

struct IrHookDiagnostics {
    bool hooksInstalled = false;
    u32 svcStubsPatched = 0;
    IrServiceKind detectedService = IrServiceKind::None;
    Handle trackedSrvHandle = 0;
    Handle trackedIrHandle = 0;
    Handle virtualRecvEvent = 0;
    u32 txPacketsSeen = 0;
    u32 rxPacketsServed = 0;
    bool traceToSd = false;
};

class IrHookManager {
public:
    explicit IrHookManager(PortalEngine& engine);
    ~IrHookManager();

    // Escanea .text del juego en busca de stubs svcSendSyncRequest (svc 0x32)
    // para interceptar "ir:u" y "ir:USER" sin depender de símbolos dinámicos.
    // Hook experimental desactivado mientras se verifica el protocolo IR.
bool Install();
    void Uninstall();

    void SetTraceEnabled(bool enabled);
    const IrHookDiagnostics& GetDiagnostics() const { return _diag; }

private:
    PortalEngine& _engine;
    IrHookDiagnostics _diag{};
};

} // namespace SkylandersPortal
