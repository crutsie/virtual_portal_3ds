#pragma once
#include <3ds.h>
#include <cstdint>
#include <string>

namespace SkylandersPortal {

constexpr std::size_t SKYLANDER_DUMP_SIZE = 1024; // MIFARE Classic 1K: 64 bloques x 16 bytes
constexpr std::size_t BLOCK_SIZE = 16;
constexpr std::size_t BLOCK_COUNT = 64;
constexpr const char* SKYLANDERS_SD_DIR = "/3ds/Skylanders";

enum class SupportedGame : u8 {
    Unknown = 0,
    SpyrosAdventure,
    Giants,
    SuperChargersRacing
};

enum class IrServiceKind : u8 {
    None = 0,
    IrU,      // "ir:u" (IrDA-SIR sin framing IrNop)
    IrUser    // "ir:USER" (IrNop con cabecera 0xA5)
};

struct FigureInfo {
    bool loaded = false;
    std::string filePath;
    std::string fileName;
    u32 nuid = 0;
    u16 toyId = 0;
    u16 variantId = 0;
};

struct SupportedTitle {
    u64 titleId;
    SupportedGame game;
    const char* name;
    const char* region;
};

constexpr SupportedTitle SUPPORTED_TITLES[] = {
    { 0x0004000000036E00ULL, SupportedGame::SpyrosAdventure,     "Skylanders: Spyro's Adventure",    "USA" },
    { 0x0004000000036F00ULL, SupportedGame::SpyrosAdventure,     "Skylanders: Spyro's Adventure",    "EUR" },
    { 0x00040000000A3600ULL, SupportedGame::Giants,              "Skylanders Giants",                "USA" },
    { 0x00040000000A3500ULL, SupportedGame::Giants,              "Skylanders Giants",                "EUR" },
    { 0x0004000000165E00ULL, SupportedGame::SuperChargersRacing, "Skylanders: SuperChargers Racing", "USA" },
    { 0x000400000016AE00ULL, SupportedGame::SuperChargersRacing, "Skylanders: SuperChargers Racing", "EUR" },
};

SupportedGame IdentifyRunningGame(u64 titleId, const char** outName = nullptr);

} // namespace SkylandersPortal
