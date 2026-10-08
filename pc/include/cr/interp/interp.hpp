#pragma once

#include <cstdint>

class J3DModel;
class JPABaseEmitter;

namespace cr::interp {

bool isEnabled();
void setEnabled(bool enabled);

void beginTick();
void endTick();

void beginDraw(float alpha, bool ticked);
void endDraw();

bool isReplayDraw();

void setItem3DList(bool active);

void onModelViewCalc(J3DModel* pModel);

void loadPosMtxImm(const float mtx[3][4], unsigned int id);
void loadTexMtxImm(const float mtx[3][4], unsigned int id, int type);

const float* resolvePaneLocal(const void* pPane, const float* pLocal, float* pScratch);

void beginEmitterDraw(JPABaseEmitter* pEmitter);
void endEmitterDraw();

}  // namespace cr::interp
