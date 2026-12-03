#include "ir_hook.hpp"

namespace SkylandersPortal {

IrHookManager::IrHookManager(PortalEngine& engine) : _engine(engine) {
}

IrHookManager::~IrHookManager() {
    Uninstall();
}

// Desactivado deliberadamente: no se ha verificado el protocolo IR real.
// No escanea memoria del juego ni modifica stubs SVC.
bool IrHookManager::Install() {
    _diag.hooksInstalled = false;
    _diag.svcStubsPatched = 0;
    _diag.detectedService = IrServiceKind::None;
    _diag.trackedSrvHandle = 0;
    _diag.trackedIrHandle = 0;
    _diag.txPacketsSeen = 0;
    _diag.rxPacketsServed = 0;
    return false;
}

void IrHookManager::Uninstall() {
    _diag.hooksInstalled = false;
    _diag.svcStubsPatched = 0;
    _diag.detectedService = IrServiceKind::None;
    _diag.trackedSrvHandle = 0;
    _diag.trackedIrHandle = 0;

    if (_diag.virtualRecvEvent != 0) {
        svcCloseHandle(_diag.virtualRecvEvent);
        _diag.virtualRecvEvent = 0;
    }
}

void IrHookManager::SetTraceEnabled(bool enabled) {
    // El registro depende del hook IR, que permanece desactivado.
    _diag.traceToSd = false;
    (void)enabled;
}

} // namespace SkylandersPortal
