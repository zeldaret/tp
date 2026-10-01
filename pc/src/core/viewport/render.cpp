#include "cr/core/render/render.hpp"
#include "rainfall/render/rf/renderer.h"

namespace {

bool is3D = false;

}

namespace cr::render {

void set3DScene(bool truthy) {
    is3D = truthy;
}

bool is3DScene() {
    return is3D;
}

float getAspectRatio() {
    return (float)4.0f / (float)3.0f;
}

}
