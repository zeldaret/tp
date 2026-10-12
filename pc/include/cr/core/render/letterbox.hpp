#pragma once

#ifndef LETTERBOX_H
#define LETTERBOX_H

class J2DPicture;
class J2DGrafContext;

namespace cr::render::letterbox {
void draw(J2DGrafContext* grafPort = nullptr, unsigned char alpha = 255);
void draw(J2DPicture* picture, J2DGrafContext* grafPort = nullptr);
};

#endif
