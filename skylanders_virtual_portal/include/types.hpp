
#pragma once

#include <3ds.h>
#include <cstdint>
#include <cstddef>
#include <string>

namespace SkylandersPortal {

constexpr std::size_t SKYLANDER_DUMP_SIZE = 1024;
constexpr std::size_t BLOCK_SIZE = 16;
constexpr std::size_t BLOCK_COUNT = 64;

constexpr const char* SKYLANDERS_SD_DIR = "/3ds/Skylanders";

enum class SupportedGame : u8 {
    Unknown = 0,
    SpyrosAdventure,
    Giants,
    SuperChargersRacing,
    SwapForce,
    TrapTeam
};

enum class IrServiceKind : u8 {
    None = 0,
    IrU,
    IrUser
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

// Características conocidas de las versiones 3DS.
struct GameProfile {
    SupportedGame game;
    const char* name;
    bool supportsSwapFigures;
    bool supportsTraps;
    u8 maxFiguresOnPortal;
};

constexpr SupportedTitle SUPPORTED_TITLES[] = {
    // Spyro's Adventure
    {0x0004000000036E00ULL, SupportedGame::SpyrosAdventure,
     "Skylanders: Spyro's Adventure", "USA"},

    {0x000400000004C000ULL, SupportedGame::SpyrosAdventure,
     "Skylanders: Spyro's Adventure", "EUR"},

    // Giants
    {0x0004000000091D00ULL, SupportedGame::Giants,
     "Skylanders Giants", "USA"},

    {0x00040000000A3500ULL, SupportedGame::Giants,
     "Skylanders Giants", "EUR"},

    {0x00040000000A3600ULL, SupportedGame::Giants,
     "Skylanders Giants", "EUR/PAL"},

    // SuperChargers Racing
    {0x0004000000165E00ULL, SupportedGame::SuperChargersRacing,
     "Skylanders: SuperChargers Racing", "USA"},

    {0x000400000016AE00ULL, SupportedGame::SuperChargersRacing,
     "Skylanders: SuperChargers Racing", "EUR"},

    // SWAP Force
    {0x00040000000E6500ULL, SupportedGame::SwapForce,
     "Skylanders SWAP Force", "USA"},

    {0x00040000000E7F00ULL, SupportedGame::SwapForce,
     "Skylanders SWAP Force", "EUR"},

    // Trap Team
    {0x0004000000131200ULL, SupportedGame::TrapTeam,
     "Skylanders Trap Team", "USA"},

    {0x000400000013BE00ULL, SupportedGame::TrapTeam,
     "Skylanders Trap Team", "EUR"}
};

constexpr GameProfile GAME_PROFILES[] = {
    {SupportedGame::SpyrosAdventure,
     "Spyro's Adventure", false, false, 1},

    {SupportedGame::Giants,
     "Giants", false, false, 1},

    {SupportedGame::SuperChargersRacing,
     "SuperChargers Racing", false, false, 1},

    {SupportedGame::SwapForce,
     "SWAP Force", true, false, 1},

    {SupportedGame::TrapTeam,
     "Trap Team", false, true, 1}
};

SupportedGame IdentifyRunningGame(
    u64 titleId,
    const char** outName = nullptr
);

inline const GameProfile* GetGameProfile(SupportedGame game) {
    for (const auto& profile : GAME_PROFILES) {
        if (profile.game == game) {
            return &profile;
        }
    }

    return nullptr;
}

} // namespace SkylandersPortal
