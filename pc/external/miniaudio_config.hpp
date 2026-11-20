#pragma once

#define MA_NO_DEVICE_IO // SDL owns the audio devices
#define MA_NO_THREADING // we do our own locking
#define MA_NO_ENCODING
#define MA_NO_GENERATION
#define MA_NO_NODE_GRAPH
#define MA_NO_ENGINE
#define MA_NO_RESOURCE_MANAGER

#include "miniaudio/miniaudio.h"
