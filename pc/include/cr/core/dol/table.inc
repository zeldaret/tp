#include "cr/core/dol/assets.hpp"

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

#define l_M_Kusa_9qDL   (l_M_Kusa_9qDL_get())
#define l_M_Kusa_9q_cDL (l_M_Kusa_9q_cDL_get())
#define l_M_TenGusaDL   (l_M_TenGusaDL_get())
#define l_M_kusa05_RGBATEX (l_M_kusa05_RGBATEX_get())
#define l_M_Hijiki00TEX    (l_M_Hijiki00TEX_get())
