#pragma once
#include "types.hpp"

namespace SkylandersPortal {

class FigureLoader {
public:
    FigureLoader() = default;

    // Carga experimental de un archivo de 1024 bytes desde la SD.
    // La estructura interna y los offsets todavía no están verificados.
    // El archivo original se abre solo en lectura y se copia a RAM.
    bool LoadFromSd(const std::string& fullPath, std::string& outError);
    bool Reload(std::string& outError);
    void Unload();

    bool IsLoaded() const { return _info.loaded; }
    const FigureInfo& GetInfo() const { return _info; }

    bool ReadBlock(u8 blockIndex, u8* out16Bytes) const;
    bool WriteBlockRamOnly(u8 blockIndex, const u8* in16Bytes);

private:
    FigureInfo _info{};
    u8 _ramImage[SKYLANDER_DUMP_SIZE]{};
};

} // namespace SkylandersPortal
