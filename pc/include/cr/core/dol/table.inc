#include "cr/core/dol/assets.hpp"

// forward decls
static uint8_t* l_M_Hijiki00TEX_get();
static uint8_t* l_M_kusa05_RGBATEX_get();
static uint8_t* l_J_Ohana00_64TEX_get();
static uint8_t* l_J_Ohana01_64128_0419TEX_get();

#define l_M_Hijiki00TEX             (l_M_Hijiki00TEX_get())
#define l_M_kusa05_RGBATEX          (l_M_kusa05_RGBATEX_get())
#define l_J_Ohana00_64TEX           (l_J_Ohana00_64TEX_get())
#define l_J_Ohana01_64128_0419TEX   (l_J_Ohana01_64128_0419TEX_get())

// src/d/actor/d_a_mant.cpp

PC_REL_ASSET(l_Egnd_mantTEX,   d_a_mant, 0x1C00, 0x4000);
PC_REL_ASSET(l_Egnd_mantTEX_U, d_a_mant, 0x5C00, 0x4000);
PC_REL_ASSET(l_Egnd_mantPAL,   d_a_mant, 0x9C00, 0x60);
PC_REL_ASSET(l_Egnd_mantDL,    d_a_mant, 0xA9A0, 0x3EC);

#define l_Egnd_mantTEX   (l_Egnd_mantTEX_get())
#define l_Egnd_mantTEX_U (l_Egnd_mantTEX_U_get())
#define l_Egnd_mantPAL   (l_Egnd_mantPAL_get())
#define l_Egnd_mantDL    (l_Egnd_mantDL_get())

// src/d/actor/d_grass.inc

PC_REL_ASSET(l_M_kusa05_RGBATEX, d_a_grass, 0x7680, 0x800);
PC_REL_ASSET(l_M_Hijiki00TEX,    d_a_grass, 0x7E80, 0x800);
PC_REL_ASSET(l_M_Kusa_9qDL,   d_a_grass, 0x8B00, 0xCB);
PC_REL_ASSET(l_M_Kusa_9q_cDL, d_a_grass, 0x8BE0, 0xCB);
PC_REL_ASSET(l_M_TenGusaDL,   d_a_grass, 0x8CC0, 0xD4);
PC_REL_ASSET_MATDL(l_Tengusa_matDL,    d_a_grass, 0x8DA0, 0xA8, l_M_Hijiki00TEX);
PC_REL_ASSET_MATDL(l_kusa9q_matDL,     d_a_grass, 0x8E60, 0xA8, l_M_kusa05_RGBATEX);
PC_REL_ASSET_MATDL(l_kusa9q_l4_matDL,  d_a_grass, 0x8F20, 0xA8, l_M_kusa05_RGBATEX);

#define l_kusa9q_matDL    (l_kusa9q_matDL_get())
#define l_kusa9q_l4_matDL (l_kusa9q_l4_matDL_get())
#define l_Tengusa_matDL (l_Tengusa_matDL_get())
#define l_M_Kusa_9qDL   (l_M_Kusa_9qDL_get())
#define l_M_Kusa_9q_cDL (l_M_Kusa_9q_cDL_get())
#define l_M_TenGusaDL   (l_M_TenGusaDL_get())

// src/d/actor/d_flower.inc

PC_REL_ASSET(l_J_Ohana00_64TEX, d_a_grass, 0x9060, 0x800);
PC_REL_ASSET(l_J_hana01DL,      d_a_grass, 0xB7C0, 0x138);
PC_REL_ASSET(l_J_hana01_c_00DL, d_a_grass, 0xB900, 0xDE);
PC_REL_ASSET(l_J_hana01_c_01DL, d_a_grass, 0xB9E0, 0x128);
PC_REL_ASSET(l_J_hana00DL,   d_a_grass, 0x9D20, 0x150);
PC_REL_ASSET(l_J_hana00_cDL, d_a_grass, 0x9E80, 0xDE);
PC_REL_ASSET(l_J_Ohana01_64128_0419TEX, d_a_grass, 0xA0A0, 0x1000);
PC_REL_ASSET_MATDL(l_matDL,       d_a_grass, 0x9F60, 0x99, l_J_Ohana00_64TEX);
PC_REL_ASSET_MATDL(l_matLight4DL, d_a_grass, 0xA000, 0x99, l_J_Ohana00_64TEX);

#define l_matDL (l_matDL_get())
#define l_J_hana00DL   (l_J_hana00DL_get())
#define l_J_hana00_cDL (l_J_hana00_cDL_get())
#define l_J_hana01DL      (l_J_hana01DL_get())
#define l_J_hana01_c_00DL (l_J_hana01_c_00DL_get())
#define l_J_hana01_c_01DL (l_J_hana01_c_01DL_get())
#define l_matLight4DL (l_matLight4DL_get())
