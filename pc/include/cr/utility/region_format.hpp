#pragma once

#ifndef REGION_FORMAT_H
#define REGION_FORMAT_H

#include <cstdint>
#include <array>

// Disc image format magic bytes (file byte order, from Dolphin source).
struct DiscImageFormat {
    std::array<uint8_t,4> magic;
    const char* name;
    bool supported;
};

constexpr std::array<DiscImageFormat,7> IMAGE_FORMATS = {{
    {{'C','I','S','O'},       "CISO", true },
    {{'W','I','A',0x01},      "WIA",  true },
    {{'R','V','Z',0x01},      "RVZ",  true },
    {{0x01,0xC0,0x0B,0xB1},   "GCZ",  true },
    {{0xAE,0x0F,0x38,0xA2},   "TGC",  false},
    {{'W','B','F','S'},       "WBFS", true },
    {{'E','G','G','S'},       "NFS",  false}
}};

// Raw discs carry no container magic. ISO and GCM
constexpr std::array<std::array<uint8_t,6>,3> RAW_DISC_IDS = {{
    {'G','Z','2','E','0','1'}, // GC USA
    {'G','Z','2','J','0','1'}, // GC Japan
    {'G','Z','2','P','0','1'}  // GC PAL
    // {'R','Z','D','E','0','1'}, // Wii USA
    // {'R','Z','D','J','0','1'}, // Wii Japan
    // {'R','Z','D','P','0','1'}  // Wii PAL
}};

/*

(Some may be wrong, and feel free to add more. These are useful to have saved.)

All formats:
GZ2E01    - GC USA
GZ2J01    - GC Japan
GZ2P01    - GC PAL
RZDE01_00 - Wii USA (Rev. 1)
RZDE01_02 - Wii USA (Rev. 2)
RZDJ01    - Wii Japan
RZDP01    - Wii PAL

Shield    - Decomp
ShieldD   - Also decomp
*/

constexpr const char* REGIONS[] = {
    "GZ2E01", // GC US
    "GZ2J01", // GC Japan
    "GZ2P01", // GC PAL
    // "RZDE01_00", // Wii US
    // "RZDE01_02", // Wii US
    // "RZDJ01", // Wii Japan
    // "RZDP01", // Wii PAL
};
constexpr size_t NUM_REGIONS = sizeof(REGIONS) / sizeof(REGIONS[0]);

#endif
