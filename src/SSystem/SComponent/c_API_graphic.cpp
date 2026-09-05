/**
 * c_API_graphic.cpp
 *
 */

#include "SSystem/SComponent/c_API_graphic.h"
#include "SSystem/SComponent/c_API.h"

void cAPIGph_Painter() {
#if PLATFORM_PC
    if (g_cAPI_Interface.painterMtd == NULL) {
        return;
    }
#endif
    g_cAPI_Interface.painterMtd();
}

void cAPIGph_BeforeOfDraw() {
#if PLATFORM_PC
    if (g_cAPI_Interface.beforeOfDrawMtd == NULL) {
        return;
    }
#endif
    g_cAPI_Interface.beforeOfDrawMtd();
}

void cAPIGph_AfterOfDraw() {
#if PLATFORM_PC
    if (g_cAPI_Interface.afterOfDrawMtd == NULL) {
        return;
    }
#endif
    g_cAPI_Interface.afterOfDrawMtd();
}
