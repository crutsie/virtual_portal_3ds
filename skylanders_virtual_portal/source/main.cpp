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

static void RefreshPortalMenuLabel() {
    if (!g_TogglePortalEntry) return;
    g_TogglePortalEntry->Name() = "Virtual Portal: DISABLED (testing)";
}

// El transporte IR no se activa hasta verificar el protocolo real de cada juego.
static void ToggleVirtualPortalFunc(MenuEntry* entry) {
    (void)entry;
    g_PortalEngine.SetEnabled(false);
    MessageBox(
        "Emulacion desactivada",
        "El protocolo IR todavia no esta verificado. "
        "La interceptacion permanece desactivada para evitar cierres del juego."
    )();
    RefreshPortalMenuLabel();
}

static void SelectSkylanderFunc(MenuEntry* entry) {
    (void)entry;
    std::string selectedPath;
    if (!BrowseSkylanderDump(selectedPath)) return;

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
        "Archivo: %s\nToy ID provisional: 0x%04X\nVariant provisional: 0x%04X\nNUID: %08lX\n\nLa figura solo esta cargada en RAM; aun no se emula en el juego.",
        info.fileName.c_str(),
        info.toyId,
        info.variantId,
        info.nuid
    );
    MessageBox("Dump cargado (experimental)", summary)();
}

static void RemoveSkylanderFunc(MenuEntry* entry) {
    (void)entry;
    if (!g_FigureLoader.IsLoaded()) {
        MessageBox("Sin figura activa", "No hay ningun dump cargado.")();
        return;
    }
    g_FigureLoader.Unload();
    g_PortalEngine.NotifyFigureRemoved();
    MessageBox("Dump retirado", "La copia de la figura en RAM se ha eliminado.")();
}

static void CurrentSkylanderFunc(MenuEntry* entry) {
    (void)entry;
    const char* gameName = nullptr;
    IdentifyRunningGame(Process::GetTitleID(), &gameName);

    char buf[320];
    if (g_FigureLoader.IsLoaded()) {
        const auto& info = g_FigureLoader.GetInfo();
        std::snprintf(
            buf,
            sizeof(buf),
            "Juego: %s\nEmulacion IR: DESACTIVADA (protocolo sin verificar)\n\nDump: %s\nToy ID provisional: 0x%04X\nVariant provisional: 0x%04X\nNUID: %08lX",
            gameName,
            info.fileName.c_str(),
            info.toyId,
            info.variantId,
            info.nuid
        );
    } else {
        std::snprintf(
            buf,
            sizeof(buf),
            "Juego: %s\nEmulacion IR: DESACTIVADA\n\nNo hay ningun dump cargado.",
            gameName
        );
    }
    MessageBox("Estado del Virtual Portal", buf)();
}

static void ReloadFigureFunc(MenuEntry* entry) {
    (void)entry;
    std::string err;
    if (!g_FigureLoader.Reload(err)) {
        MessageBox("No se pudo recargar", err)();
        return;
    }
    g_PortalEngine.NotifyFigurePlaced();
    MessageBox("Dump recargado", "Se ha restaurado la copia en RAM desde el archivo original de la SD.")();
}

int main(void) {
    g_PortalEngine.SetEnabled(false);

    auto* menu = new PluginMenu(
        "Skylanders Virtual Portal",
        0, 1, 0,
        "Gestor experimental de dumps Skylanders desde la tarjeta SD. La emulacion IR esta desactivada."
    );

    menu->SynchronizeWithFrame(true);
    menu->ShowWelcomeMessage(false);
    menu->SetHexEditorState(false);

    auto* folder = new MenuFolder("Skylanders Virtual Portal");

    g_TogglePortalEntry = new MenuEntry(
        "Virtual Portal: DISABLED (testing)",
        nullptr,
        ToggleVirtualPortalFunc,
        "La emulacion IR esta desactivada temporalmente durante las pruebas."
    );
    folder->Append(g_TogglePortalEntry);

    folder->Append(new MenuEntry(
        "Select Skylander dump",
        nullptr,
        SelectSkylanderFunc,
        "Explora la carpeta de Skylanders de la SD y carga un archivo para inspeccion experimental."
    ));

    folder->Append(new MenuEntry(
        "Remove Skylander dump",
        nullptr,
        RemoveSkylanderFunc,
        "Elimina de RAM el dump cargado."
    ));

    folder->Append(new MenuEntry(
        "Current Skylander",
        nullptr,
        CurrentSkylanderFunc,
        "Muestra el juego detectado y los datos provisionales del dump cargado."
    ));

    folder->Append(new MenuEntry(
        "Reload dump",
        nullptr,
        ReloadFigureFunc,
        "Vuelve a leer el archivo original de la SD hacia RAM."
    ));

    *menu += folder;
    menu->Run();

    g_IrHook.Uninstall();
    delete menu;
    return 0;
}

} // namespace CTRPluginFramework
