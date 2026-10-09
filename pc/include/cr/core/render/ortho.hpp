#pragma once

#ifndef ORTHO_H
#define ORTHO_H

class J2DGrafContext;

namespace cr::render::ortho {

bool isFullWidthOrtho();
void fullWidthOrtho(J2DGrafContext* grafPort);
void resetOrtho(J2DGrafContext* grafPort);
void unsetOrtho();
void toggleMenuScale(bool toggle);

};

#endif
