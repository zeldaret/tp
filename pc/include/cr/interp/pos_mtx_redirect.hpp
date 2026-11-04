#pragma once

extern "C" void cr_GXLoadPosMtxImm(const float mtx[3][4], unsigned int id);

#define GXLoadPosMtxImm cr_GXLoadPosMtxImm
