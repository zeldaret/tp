#include "cr/core/game_version.hpp"

#include "cr/boot/assets/dvd_provider.hpp"
#include "cr/core/config/config.hpp"
#include "cr/utility/log.hpp"

#include "dolphin/dvd.h"
#include "dolphin/os.h"

#ifdef __SWITCH__
extern "C" {
#include <switch/result.h>
#include <switch/services/set.h>
}
#else
#include <SDL3/SDL_locale.h>
#include <SDL3/SDL_stdinc.h>
#endif

#include <cstdlib>
#include <cstring>
#include <fstream>

CR_FILENAME_LOGGER();

namespace {
    constexpr size_t kGameCodeOffset = 0x00;
    constexpr size_t kGameCodeLength = 4;
    constexpr size_t kMakerCodeOffset = 0x04;
    constexpr size_t kMakerCodeLength = 2;
    constexpr size_t kDiscNumberOffset = 0x06;
    constexpr size_t kDiscRevisionOffset = 0x07;
    constexpr size_t kDiscHeaderLength = 0x08;

    constexpr int kAnyRevision = -1;

    struct KnownDisc {
        const char *gameCode;
        const char *makerCode;
        int revision;
        cr::game::Version version;
    };

    constexpr KnownDisc kKnownDiscs[] = {
        {"GZ2E", "01", kAnyRevision, cr::game::Version::GcnUsa},
        {"GZ2P", "01", kAnyRevision, cr::game::Version::GcnPal},
        {"GZ2J", "01", kAnyRevision, cr::game::Version::GcnJpn},
        // {"RZDE", "01", 0x00, cr::game::Version::WiiUsaR0},
        // {"RZDE", "01", 0x02, cr::game::Version::WiiUsaR2},
        // {"RZDP", "01", kAnyRevision, cr::game::Version::WiiPal},
        // {"RZDJ", "01", kAnyRevision, cr::game::Version::WiiJpn},
    };

    struct VersionName {
        cr::game::Version version;
        const char *name;
    };

    constexpr VersionName kVersionNames[] = {
        {cr::game::Version::GcnUsa, "GameCube USA"},
        {cr::game::Version::GcnPal, "GameCube PAL"},
        {cr::game::Version::GcnJpn, "GameCube Japan"},
        {cr::game::Version::WiiUsaR0, "Wii USA (Rev 0)"},
        {cr::game::Version::WiiUsaR2, "Wii USA (Rev 2)"},
        {cr::game::Version::WiiPal, "Wii PAL"},
        {cr::game::Version::WiiJpn, "Wii Japan"},
        {cr::game::Version::WiiKor, "Wii Korea"},
        {cr::game::Version::WiiUsaKiosk, "Wii USA (Kiosk)"},
        {cr::game::Version::WiiPalKiosk, "Wii PAL (Kiosk)"},
        {cr::game::Version::Shield, "Shield"},
        {cr::game::Version::ShieldProd, "Shield (Production)"},
        {cr::game::Version::ShieldDebug, "Shield (Debug)"},
    };

    bool g_initialized = false;
    cr::game::Version g_version = cr::game::Version::GcnUsa;
    cr::game::DiscIdentity g_identity{};

    bool matchesDisc(const KnownDisc &known, const cr::game::DiscIdentity &identity) {
        return std::strcmp(known.gameCode, identity.gameCode) == 0 &&
               std::strcmp(known.makerCode, identity.makerCode) == 0;
    }

    void insertDisc(const cr::game::DiscIdentity &identity) {
        DVDDiskID diskId{};
        std::memcpy(diskId.gameName, identity.gameCode, sizeof(diskId.gameName));
        std::memcpy(diskId.company, identity.makerCode, sizeof(diskId.company));
        diskId.diskNumber = identity.discNumber;
        diskId.gameVersion = identity.discRevision;
        DVDSetCurrentDiskID(&diskId);
    }

    constexpr int kAutoLanguage = -1;

    struct SystemLanguage {
        const char *code;
        int language;
    };

    constexpr SystemLanguage kSystemLanguages[] = {
        {"en", OS_LANGUAGE_ENGLISH},
        {"de", OS_LANGUAGE_GERMAN},
        {"fr", OS_LANGUAGE_FRENCH},
        {"es", OS_LANGUAGE_SPANISH},
        {"it", OS_LANGUAGE_ITALIAN},
    };

    const char *languageName(int language) {
        for (const auto &entry: kSystemLanguages) {
            if (entry.language == language) {
                return entry.code;
            }
        }
        return "en";
    }

#ifdef __SWITCH__
    int detectSystemLanguage() {
        if (R_FAILED(setInitialize())) {
            return OS_LANGUAGE_ENGLISH;
        }

        u64 packedCode = 0;
        const Result result = setGetSystemLanguage(&packedCode);
        setExit();
        if (R_FAILED(result)) {
            return OS_LANGUAGE_ENGLISH;
        }

        const char language[3] = {
            static_cast<char>(packedCode & 0xFF),
            static_cast<char>((packedCode >> 8) & 0xFF),
            0
        };

        for (const auto &entry: kSystemLanguages) {
            if (std::strcmp(entry.code, language) == 0) {
                return entry.language;
            }
        }
        return OS_LANGUAGE_ENGLISH;
    }
#else
    int detectSystemLanguage() {
        int count = 0;
        SDL_Locale **locales = SDL_GetPreferredLocales(&count);
        if (!locales) {
            return OS_LANGUAGE_ENGLISH;
        }

        int result = OS_LANGUAGE_ENGLISH;
        for (int i = 0; i < count && locales[i] != nullptr; i++) {
            const char *language = locales[i]->language;
            if (!language) {
                continue;
            }

            bool matched = false;
            for (const auto &entry: kSystemLanguages) {
                if (std::strcmp(entry.code, language) == 0) {
                    result = entry.language;
                    matched = true;
                    break;
                }
            }

            if (matched) {
                break;
            }
        }

        SDL_free(locales);
        return result;
    }
#endif
} // namespace

bool cr::game::ReadDiscIdentity(const std::filesystem::path &gameRoot, DiscIdentity &out) {
    char header[kDiscHeaderLength];

    if (!cr::assets::dvd::readBootHeader(header, sizeof(header))) {
        const std::filesystem::path bootPath = gameRoot / "sys" / "boot.bin";

        std::ifstream in(bootPath, std::ios::binary);
        if (!in) {
            LOG_ERROR("Cannot open disc header at {}", bootPath.string());
            return false;
        }

        in.read(header, sizeof(header));
        if (static_cast<size_t>(in.gcount()) != sizeof(header)) {
            LOG_ERROR("Disc header at {} is truncated ({} of {} bytes)",
                      bootPath.string(), in.gcount(), sizeof(header));
            return false;
        }
    }

    std::memcpy(out.gameCode, header + kGameCodeOffset, kGameCodeLength);
    out.gameCode[kGameCodeLength] = '\0';
    std::memcpy(out.makerCode, header + kMakerCodeOffset, kMakerCodeLength);
    out.makerCode[kMakerCodeLength] = '\0';
    out.discNumber = static_cast<uint8_t>(header[kDiscNumberOffset]);
    out.discRevision = static_cast<uint8_t>(header[kDiscRevisionOffset]);
    return true;
}

bool cr::game::IdentifyDisc(const DiscIdentity &identity, Version &out) {
    for (const auto &known: kKnownDiscs) {
        if (matchesDisc(known, identity) && known.revision == identity.discRevision) {
            out = known.version;
            return true;
        }
    }

    for (const auto &known: kKnownDiscs) {
        if (matchesDisc(known, identity) && known.revision == kAnyRevision) {
            out = known.version;
            return true;
        }
    }

    for (const auto &known: kKnownDiscs) {
        if (matchesDisc(known, identity)) {
            LOG_WARN("Disc {}{} has unrecognised revision {}; treating it as {}",
                     identity.gameCode, identity.makerCode, identity.discRevision,
                     Name(known.version));
            out = known.version;
            return true;
        }
    }

    return false;
}

bool cr::game::Init(const std::filesystem::path &gameRoot) {
    DiscIdentity identity{};
    if (!ReadDiscIdentity(gameRoot, identity)) {
        return false;
    }

    Version version = Version::GcnUsa;
    if (!IdentifyDisc(identity, version)) {
        LOG_ERROR("Unsupported disc {}{} (revision {}). "
                  "Supported discs are GZ2E01, GZ2P01 and GZ2J01. Wii discs are not supported yet.",
                  identity.gameCode, identity.makerCode, identity.discRevision);
        return false;
    }

    g_identity = identity;
    g_version = version;
    g_initialized = true;
    insertDisc(identity);

    LOG_INFO("Game version: {} ({}{} revision {})",
             Name(version), identity.gameCode, identity.makerCode, identity.discRevision);
    return true;
}

cr::game::Version cr::game::Current() {
    if (!g_initialized) {
        AbortUninitialized();
    }
    return g_version;
}

const char *cr::game::Name(Version version) {
    for (const auto &entry: kVersionNames) {
        if (entry.version == version) {
            return entry.name;
        }
    }
    return "Unknown";
}

bool cr::game::IsGcn() {
    const Version version = Current();
    return version >= Version::GcnUsa && version <= Version::GcnJpn;
}

bool cr::game::IsWii() {
    const Version version = Current();
    return version >= Version::WiiUsaR0 && version <= Version::WiiPalKiosk;
}

bool cr::game::IsRegionUsa() {
    const Version version = Current();
    return version == Version::GcnUsa || version == Version::WiiUsaR0 ||
           version == Version::WiiUsaR2 || version == Version::WiiUsaKiosk;
}

bool cr::game::IsRegionPal() {
    const Version version = Current();
    return version == Version::GcnPal || version == Version::WiiPal ||
           version == Version::WiiPalKiosk;
}

bool cr::game::IsRegionJpn() {
    const Version version = Current();
    return version == Version::GcnJpn || version == Version::WiiJpn;
}

void cr::game::ApplyLanguage() {
    const int configured = Config::game.language.value;

    if (configured >= OS_LANGUAGE_ENGLISH && configured <= OS_LANGUAGE_ITALIAN) {
        OSSetLanguage(static_cast<uint8_t>(configured));
        LOG_INFO("Game language set from config: {}", languageName(configured));
        return;
    }

    if (configured != kAutoLanguage) {
        LOG_WARN("Language {} in config is out of range; falling back to the system locale.",
                 configured);
    }

    const int detected = detectSystemLanguage();
    OSSetLanguage(static_cast<uint8_t>(detected));
    LOG_INFO("Game language detected from system locale: {}", languageName(detected));
}

void cr::game::AbortUninitialized() {
    LOG_ERROR("Game version queried before cr::game::Init ran.");
    std::abort();
}
