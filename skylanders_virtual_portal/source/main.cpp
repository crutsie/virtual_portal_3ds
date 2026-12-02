#include <3ds.h>
#include <CTRPluginFramework.hpp>
#include "types.hpp"
#include "figure_loader.hpp"
#include "sd_browser.hpp"
#include "portal_engine.hpp"
#include "ir_hook.hpp"
#include <cstdio>

namespace CTRPluginFramework {

using namespace SkylandersPortal;

static FigureLoader g_FigureLoader;
static PortalEngine g_PortalEngine(g_FigureLoader);
static IrHookManager g_IrHook(g_PortalEngine);

static MenuEntry* g_TogglePortalEntry = nullptr;
static MenuEntry* g_TraceEntry = nullptr;

static void RefreshPortalMenuLabel() {
    if (!g_TogglePortalEntry) return;
    g_TogglePortalEntry->Name() = g_PortalEngine.IsEnabled()
        ? "Virtual Portal: ON"
        : "Virtual Portal: OFF";
}

static void ToggleVirtualPortalFunc(MenuEntry* entry) {
    bool nextState = !g_PortalEngine.IsEnabled();
    if (nextState && !g_IrHook.GetDiagnostics().hooksInstalled) {
        g_IrHook.Install();
    }
    g_PortalEngine.SetEnabled(nextState);
    RefreshPortalMenuLabel();

    if (nextState) {
        MessageBox(
            "Virtual Portal activado",
            g_FigureLoader.IsLoaded()
                ? "Emulación lista con figura: " + g_FigureLoader.GetInfo().fileName
                : "Portal activo sin figura. Usa 'Select Skylander' para cargar un dump."
        )();
    }
}

static void SelectSkylanderFunc(MenuEntry* entry) {
    std::string selectedPath;
    if (!BrowseSkylanderDump(selectedPath)) {
        return;
    }

    std::string err;
    if (!g_FigureLoader.LoadFromSd(selectedPath, err)) {
        MessageBox("Error al cargar Skylander", err)();
        return;
    }

    g_PortalEngine.NotifyFigurePlaced();

    char summary[256];
    const auto& info = g_FigureLoader.GetInfo();
    std::snprintf(
        summary,
        sizeof(summary),
        "Archivo: %s\nToy ID: 0x%04X | Variant: 0x%04X\nNUID: %08lX\n\nEl archivo original en SD no ha sido modificado.",
        info.fileName.c_str(),
        info.toyId,
        info.variantId,
        info.nuid
    );
    MessageBox("Skylander cargado en RAM", summary)();
}

static void RemoveSkylanderFunc(MenuEntry* entry) {
    if (!g_FigureLoader.IsLoaded()) {
        MessageBox("Sin figura activa", "No hay ningún Skylander colocado actualmente en el portal virtual.")();
        return;
    }
    g_FigureLoader.Unload();
    g_PortalEngine.NotifyFigureRemoved();
    MessageBox("Figura retirada", "El Skylander ha sido retirado del portal virtual.")();
}

static void CurrentSkylanderFunc(MenuEntry* entry) {
    const auto& diag = g_IrHook.GetDiagnostics();
    const char* gameName = nullptr;
    IdentifyRunningGame(Process::GetTitleID(), &gameName);

    const char* irName = "Sin detectar aún";
    if (diag.detectedService == IrServiceKind::IrU) irName = "ir:u (IrDA-SIR)";
    else if (diag.detectedService == IrServiceKind::IrUser) irName = "ir:USER (IrNop)";

    char buf[384];
    if (g_FigureLoader.IsLoaded()) {
        const auto& info = g_FigureLoader.GetInfo();
        std::snprintf(
            buf,
            sizeof(buf),
            "Juego: %s\nPortal Virtual: %s\nServicio IR: %s (stubs: %lu)\nTX/RX IPC: %lu / %lu\n\nFigura: %s\nToy ID: 0x%04X | Variant: 0x%04X | NUID: %08lX",
            gameName,
            g_PortalEngine.IsEnabled() ? "ON" : "OFF",
            irName,
            diag.svcStubsPatched,
            diag.txPacketsSeen,
            diag.rxPacketsServed,
            info.fileName.c_str(),
            info.toyId,
            info.variantId,
            info.nuid
        );
    } else {
        std::snprintf(
            buf,
            sizeof(buf),
            "Juego: %s\nPortal Virtual: %s\nServicio IR: %s (stubs: %lu)\nTX/RX IPC: %lu / %lu\n\nFigura: Ninguna colocada",
            gameName,
            g_PortalEngine.IsEnabled() ? "ON" : "OFF",
            irName,
            diag.svcStubsPatched,
            diag.txPacketsSeen,
            diag.rxPacketsServed
        );
    }
    MessageBox("Current Skylander", buf)();
}

static void ReloadFigureFunc(MenuEntry* entry) {
    std::string err;
    if (!g_FigureLoader.Reload(err)) {
        MessageBox("No se pudo recargar", err)();
        return;
    }
    g_PortalEngine.NotifyFigurePlaced();
    MessageBox("Figura recargada", "Se ha restaurado la copia en RAM desde el dump original en /3ds/Skylanders/.")();
}

static void ToggleTraceFunc(MenuEntry* entry) {
    bool next = !g_IrHook.GetDiagnostics().traceToSd;
    g_IrHook.SetTraceEnabled(next);
    if (g_TraceEntry) {
        g_TraceEntry->Name() = next ? "IR IPC Trace Log: ON" : "IR IPC Trace Log: OFF";
    }
}

int main(void) {
    auto* menu = new PluginMenu(
        "Skylanders Virtual Portal",
        0, 1, 0,
        "Emulador experimental del Portal of Power por IR (ir:u / ir:USER) mediante CTRPluginFramework."
    );

    menu->SynchronizeWithFrame(true);
    menu->ShowWelcomeMessage(false);
    menu->SetHexEditorState(false);

    auto* folder = new MenuFolder("Skylanders Virtual Portal");

    g_TogglePortalEntry = new MenuEntry(
        "Virtual Portal: OFF",
        nullptr,
        ToggleVirtualPortalFunc,
        "Activa o desactiva la interceptación IPC del portal infrarrojo."
    );
    folder->Append(g_TogglePortalEntry);

    folder->Append(new MenuEntry(
        "Select Skylander",
        nullptr,
        SelectSkylanderFunc,
        "Explora /3ds/Skylanders/ en la tarjeta SD y carga un dump de 1024 bytes."
    ));

    folder->Append(new MenuEntry(
        "Remove Skylander",
        nullptr,
        RemoveSkylanderFunc,
        "Retira la figura virtual actual sin cerrar el juego."
    ));

    folder->Append(new MenuEntry(
        "Current Skylander",
        nullptr,
        CurrentSkylanderFunc,
        "Muestra la figura activa, Toy ID, servicio IR detectado y contadores IPC."
    ));

    folder->Append(new MenuEntry(
        "Reload Figure",
        nullptr,
        ReloadFigureFunc,
        "Vuelve a leer el dump original desde la SD hacia RAM."
    ));

    g_TraceEntry = new MenuEntry(
        "IR IPC Trace Log: OFF",
        nullptr,
        ToggleTraceFunc,
        "Registra paquetes IR en /3ds/Skylanders/ir_trace.log para depuración en consola real."
    );
    folder->Append(g_TraceEntry);

    *menu += folder;

    g_IrHook.Install();
    menu->Run();

    g_IrHook.Uninstall();
    delete menu;
    return 0;
}

} // namespace CTRPluginFramework
