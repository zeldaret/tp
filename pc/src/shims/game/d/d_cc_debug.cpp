/**
 * d_cc_debug_pc.cpp
 *
 * PC stub implementations for collision debug features.
 */

#include <dolphin/types.h>

class fopAc_ac_c;

class dCcS {
public:
    static bool ChkActor(fopAc_ac_c*);
};

bool dCcS::ChkActor(fopAc_ac_c*) { return false; }
