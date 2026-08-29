/**
 * d_jstudio_pc.cpp
 *
 * PC stub implementations for JStudio camera/preview editor.
 * GameCube/Wii had development tools for editing camera paths and previewing scenes.
 */

#include <dolphin/types.h>

namespace JStage {
    class TSystem;
}

namespace JStudio {
    class TControl;
}

class JUTGamePad;

// dJcame_c - JStudio camera editor stubs
class dJcame_c {
public:
    static void* m_myObj;
    static void create(JStage::TSystem const*, float, JUTGamePad&);
    static void remove();
    static void update();
    static void show2D();
    static void show3D(float (*)[4]);
};

void* dJcame_c::m_myObj = nullptr;
void dJcame_c::create(JStage::TSystem const*, float, JUTGamePad&) {}
void dJcame_c::remove() {}
void dJcame_c::update() {}
void dJcame_c::show2D() {}
void dJcame_c::show3D(float (*)[4]) {}

// dJprev_c - JStudio previewer stubs
class dJprev_c {
public:
    static void* m_myObj;
    static void create(JStudio::TControl*, JUTGamePad const&);
    static void remove();
    static void update();
    static void show2D();
    static void show3D(float (*)[4]);
};

void* dJprev_c::m_myObj = nullptr;
void dJprev_c::create(JStudio::TControl*, JUTGamePad const&) {}
void dJprev_c::remove() {}
void dJprev_c::update() {}
void dJprev_c::show2D() {}
void dJprev_c::show3D(float (*)[4]) {}
