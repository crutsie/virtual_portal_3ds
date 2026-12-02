#pragma once
#include <string>

namespace SkylandersPortal {

// Abre el selector nativo de CTRPluginFramework (Keyboard::Populate)
// comenzando en /3ds/Skylanders y permite navegar por subcarpetas.
// Devuelve true si el usuario eligió un archivo compatible.
bool BrowseSkylanderDump(std::string& outSelectedPath);

} // namespace SkylandersPortal
