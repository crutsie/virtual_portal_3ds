#include "figure_loader.hpp"
#include <CTRPluginFramework.hpp>
#include <cstring>

namespace SkylandersPortal {

using namespace CTRPluginFramework;


SupportedGame IdentifyRunningGame(u64 titleId, const char** outName) {
    for (const auto& entry : SUPPORTED_TITLES) {
        if (entry.titleId == titleId) {
            if (outName) {
                *outName = entry.name;
            }

            return entry.game;
        }
    }

    if (outName) {
        *outName = "Juego no listado";
    }

    return SupportedGame::Unknown;
}


static std::string ExtractFileName(const std::string& path) {
    auto pos = path.find_last_of('/');
    if (pos == std::string::npos) return path;
    return path.substr(pos + 1);
}

bool FigureLoader::LoadFromSd(const std::string& fullPath, std::string& outError) {
    File file;
    int res = File::Open(file, fullPath, File::READ);
    if (res != 0) {
        outError = "No se pudo abrir el archivo en modo lectura.";
        return false;
    }

    u64 size = file.GetSize();
    if (size != SKYLANDER_DUMP_SIZE) {
        file.Close();
        outError = "Tamano no compatible. El cargador experimental actual solo acepta archivos de 1024 bytes.";
        return false;
    }

    u8 tempBuf[SKYLANDER_DUMP_SIZE]{};
    if (file.Read(tempBuf, SKYLANDER_DUMP_SIZE) != 0) {
        file.Close();
        outError = "Error al leer los 1024 bytes del dump.";
        return false;
    }
    file.Close();

    std::memcpy(_ramImage, tempBuf, SKYLANDER_DUMP_SIZE);

    _info.loaded = true;
    _info.filePath = fullPath;
    _info.fileName = ExtractFileName(fullPath);

    // Bloque 0 (0x00..0x03): NUID de 4 bytes en MIFARE Classic 1K
    _info.nuid = static_cast<u32>(_ramImage[0])
               | (static_cast<u32>(_ramImage[1]) << 8)
               | (static_cast<u32>(_ramImage[2]) << 16)
               | (static_cast<u32>(_ramImage[3]) << 24);

    // Bloque 1 (0x10..0x1F): Toy ID en offset 0x10 (LE) y Variant ID en offset 0x1C (LE)
    _info.toyId = static_cast<u16>(_ramImage[0x10])
                | (static_cast<u16>(_ramImage[0x11]) << 8);
    _info.variantId = static_cast<u16>(_ramImage[0x1C])
                    | (static_cast<u16>(_ramImage[0x1D]) << 8);

    return true;
}

bool FigureLoader::Reload(std::string& outError) {
    if (_info.filePath.empty()) {
        outError = "No hay ninguna figura seleccionada previamente.";
        return false;
    }
    std::string pathCopy = _info.filePath;
    return LoadFromSd(pathCopy, outError);
}

void FigureLoader::Unload() {
    std::memset(_ramImage, 0, sizeof(_ramImage));
    _info = FigureInfo{};
}

bool FigureLoader::ReadBlock(u8 blockIndex, u8* out16Bytes) const {
    if (!_info.loaded || !out16Bytes || blockIndex >= BLOCK_COUNT) {
        return false;
    }
    std::memcpy(out16Bytes, &_ramImage[blockIndex * BLOCK_SIZE], BLOCK_SIZE);
    return true;
}

bool FigureLoader::WriteBlockRamOnly(u8 blockIndex, const u8* in16Bytes) {
    if (!_info.loaded || !in16Bytes || blockIndex >= BLOCK_COUNT) {
        return false;
    }
    // Bloque 0 (fabricante/UID) y trailers de sector (bloques 3, 7, ..., 63) son inmutables
    if (blockIndex == 0 || (blockIndex % 4) == 3) {
        return false;
    }
    std::memcpy(&_ramImage[blockIndex * BLOCK_SIZE], in16Bytes, BLOCK_SIZE);
    return true;
}

} // namespace SkylandersPortal
