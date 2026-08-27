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
