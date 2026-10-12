#include <string.h>
#include <math.h>

#include "JSystem/JKernel/JKRHeap.h"
#include "JSystem/J2DGraph/J2DGrafContext.h"
#include "JSystem/J2DGraph/J2DPicture.h"

#include "d/d_com_inf_game.h"

#include "rainfall/render/rf/renderer.h"

#include "cr/core/render/letterbox.hpp"
#include "cr/core/render/ortho.hpp"

namespace {
struct SolidTIMG {
    ResTIMG hdr;
    u8 data[32];
} ATTRIBUTE_ALIGN(32);

SolidTIMG whiteTex;
J2DPicture* pTex = nullptr;

void initWhiteTex() {
    memset(&whiteTex, 0, sizeof(whiteTex));
    ResTIMG& h = whiteTex.hdr;
    h.format = GX_TF_I4;
    h.alphaEnabled = 0;
    h.width = 8;
    h.height = 8;
    h.wrapS = GX_CLAMP;
    h.wrapT = GX_CLAMP;
    h.indexTexture = 0;
    h.mipmapEnabled = 0;
    h.minFilter = GX_NEAR;
    h.magFilter = GX_NEAR;
    h.mipmapCount = 1;
    h.imageOffset = sizeof(ResTIMG);
    memset(whiteTex.data, 0xFF, sizeof(whiteTex.data));

    DCFlushRange(&whiteTex, sizeof(whiteTex));
}

J2DPicture* getLetterboxPicture() {
    if (pTex == nullptr) {
        initWhiteTex();
        pTex = JKR_NEW J2DPicture('lbox', JGeometry::TBox2<f32>(0.0f, 0.0f, 640.0f, 480.0f),
                                  &whiteTex.hdr, NULL);
        pTex->setCornerColor(JUtility::TColor(0, 0, 0, 255));
    }
    return pTex;
}
}  // namespace

void cr::render::letterbox::draw(J2DGrafContext* grafPort, u8 alpha) {
    if (grafPort == nullptr) {
        grafPort = dComIfGp_getCurrentGrafPort();
    }

    ortho::fullWidthOrtho(grafPort);

    J2DPicture* pic = getLetterboxPicture();
    if (pic != nullptr) {
        u8 oldAlpha = pic->getAlpha();
        pic->setAlpha(alpha);

        f32 screenWidth = ceilf(rfRendererGetWindowWidth() * (448.0f / rfRendererGetWindowHeight())) + 50.0f;
        if (screenWidth < 608.0f) screenWidth = 608.0f;

        pic->draw(-ceilf((screenWidth - 608.0f) / 2.0f), 0.0f, screenWidth, 448.0f,
                  false, false, false);
        pic->setAlpha(oldAlpha);
    }

    ortho::resetOrtho(grafPort);
}

void cr::render::letterbox::draw(J2DPicture* picture, J2DGrafContext* grafPort) {
    if (grafPort == nullptr) {
        grafPort = dComIfGp_getCurrentGrafPort();
    }

    ortho::fullWidthOrtho(grafPort);

    if (picture != nullptr) {
        f32 screenWidth = ceilf(rfRendererGetWindowWidth() * (448.0f / rfRendererGetWindowHeight())) + 50.0f;
        if (screenWidth < 608.0f) screenWidth = 608.0f;

        picture->draw(-ceilf((screenWidth - 608.0f) / 2.0f), 0.0f, screenWidth, 448.0f,
                  false, false, false);
    }

    ortho::resetOrtho(grafPort);
}
