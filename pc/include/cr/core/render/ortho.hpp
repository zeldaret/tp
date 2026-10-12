#pragma once

#ifndef ORTHO_H
#define ORTHO_H

#include "JSystem/J2DGraph/J2DPane.h"

class J2DGrafContext;

namespace cr::render::ortho {

bool isFullWidthOrtho();
void fullWidthOrtho(J2DGrafContext* grafPort);
void resetOrtho(J2DGrafContext* grafPort);
void unsetOrtho();
void toggleMenuScale(bool toggle);
void correctScale(J2DPane* pane);
};

#endif
