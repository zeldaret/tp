#pragma once

#include <cstdint>
#include <filesystem>

#include "global.h"

namespace cr::game {
    enum class Version : uint8_t {
        GcnUsa = VERSION_GCN_USA,
        GcnPal = VERSION_GCN_PAL,
        GcnJpn = VERSION_GCN_JPN,
        WiiUsaR0 = VERSION_WII_USA_R0,
        WiiUsaR2 = VERSION_WII_USA_R2,
        WiiPal = VERSION_WII_PAL,
        WiiJpn = VERSION_WII_JPN,
        WiiKor = VERSION_WII_KOR,
        WiiUsaKiosk = VERSION_WII_USA_KIOSK,
        WiiPalKiosk = VERSION_WII_PAL_KIOSK,
        Shield = VERSION_SHIELD,
        ShieldProd = VERSION_SHIELD_PROD,
        ShieldDebug = VERSION_SHIELD_DEBUG,
    };

    struct DiscIdentity {
        char gameCode[5];
        char makerCode[3];
        uint8_t discNumber;
        uint8_t discRevision;
    };

    bool Init(const std::filesystem::path &gameRoot);

    Version Current();

    const char *Name(Version version);

    bool IsGcn();

    bool IsWii();

    bool IsRegionUsa();

    bool IsRegionPal();

    bool IsRegionJpn();

    bool ReadDiscIdentity(const std::filesystem::path &gameRoot, DiscIdentity &out);

    bool IdentifyDisc(const DiscIdentity &identity, Version &out);

    void ApplyLanguage();

    [[noreturn]] void AbortUninitialized();
} // namespace cr::game
