#pragma once
#include "types.hpp"

namespace SkylandersPortal {

class FigureLoader {
public:
    FigureLoader() = default;

    // Lee un dump de 1024 bytes en modo solo lectura desde la tarjeta SD.
    // Los datos se copian a un buffer en RAM para no modificar jamás el archivo original.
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
