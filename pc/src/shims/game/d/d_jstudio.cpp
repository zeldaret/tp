/**
 * d_jstudio_pc.cpp
 *
 * PC stub implementations for JStudio camera/preview editor.
 * GameCube/Wii had development tools for editing camera paths and previewing scenes.
 */

#include "d/d_jcam_editor.h"
#include "d/d_jpreviewer.h"

dJcame_c* dJcame_c::m_myObj = NULL;

void dJcame_c::create(const JStage::TSystem*, f32, JUTGamePad&) {}
void dJcame_c::remove() {}
void dJcame_c::update() {}
void dJcame_c::show2D() {}
void dJcame_c::show3D(Mtx) {}

dJprev_c* dJprev_c::m_myObj = NULL;

void dJprev_c::create(JStudio::TControl*, const JUTGamePad&) {}
void dJprev_c::remove() {}
void dJprev_c::update() {}
void dJprev_c::show2D() {}
void dJprev_c::show3D(Mtx) {}
