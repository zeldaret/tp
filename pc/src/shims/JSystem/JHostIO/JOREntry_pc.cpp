/**
 * jor_init_pc.cpp
 *
 * PC stub implementations for JOR (JSystem Host IO) init functions.
 */

#include <dolphin/types.h>

#include "JSystem/JHostIO/JORServer.h"

void JORInit() {
    JORServer::create();
}
