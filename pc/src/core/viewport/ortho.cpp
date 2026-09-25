#include "cr/core/render/ortho.hpp"
#include "JSystem/J2DGraph/J2DGrafContext.h"

namespace {

int isFullWidth = 0;

} // namespace

namespace cr::render::ortho {

bool isFullWidthOrtho() {
    return isFullWidth;
}

void fullWidthOrtho(J2DGrafContext* grafPort) {
    isFullWidth = 1;
    if (grafPort != nullptr) {
        grafPort->setPort();
    }
}

void unsetOrtho() {
    isFullWidth = 0;
}

void resetOrtho(J2DGrafContext* grafPort) {
    unsetOrtho();
    if (grafPort != nullptr) {
        grafPort->setPort();
    }
}

}
