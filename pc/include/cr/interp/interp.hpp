#pragma once

#include <cstdint>

class J3DModel;
class JPABaseEmitter;
class J2DPane;

namespace cr::interp {

bool isEnabled();
void setEnabled(bool enabled);

void beginTick();
void endTick();

void beginDraw(float alpha, bool ticked);
void endDraw();

bool isReplayDraw();
unsigned ticksThisDraw();
float drawAlpha();

void setItem3DList(bool active);

void onModelViewCalc(J3DModel* pModel);
void snapModel(J3DModel* pModel);
void requestSync(unsigned ticks = 1);
bool shadowPoseBegin(J3DModel* const* ppModels, unsigned count, float halfSize, float* pShift);
void shadowPoseEnd(J3DModel* const* ppModels, unsigned count);
void bindModelJoint(J3DModel* pDst, unsigned dstJoint, J3DModel* pSrc, unsigned srcJoint);
void trackModelShapes(J3DModel* pModel, const void* pShapeA, const void* pShapeB);

void loadPosMtxImm(const float mtx[3][4], unsigned int id);
void loadTexMtxImm(const float mtx[3][4], unsigned int id, int type);
void loadWorldMtx(const void* pBase, unsigned index, const float mtx[3][4], unsigned int id);
void loadResolvedMtx(const float mtx[3][4], unsigned int id);
void resolveWorldPos(const void* pBase, unsigned index, const float* pCur, float* pOut);
void loadShadowMtx(const float mtx[3][4], unsigned int id);
bool resolveShadowLight(const void* pKey, const void* pPrevKey, const float* pCur, float* pOut);

const float* resolveTexMtx(const float* pMtx, float* pScratch, bool strict = false);
const float* resolveTexSrt(const void* pKey, const float* pCur, float* pScratch);

void* frameScratch(unsigned bytes);
bool resolveRibbon(const float* pPrev, const float* pCur, const signed char* pPrevNrm, const signed char* pCurNrm, unsigned vertCount, float* pOutPos,
                   signed char* pOutNrm);

const float* resolvePaneLocal(const void* pPane, const float* pLocal, float* pScratch);
void beginExplicitDims(float width, float height);
void endExplicitDims(float* pWidth, float* pHeight);
const float* resolvePaneExplicit(const void* pPane, const float* pLocal, float* pScratch);
bool resolveSequenced(unsigned channel, const float* pCur, float* pOut, float jumpDist, int scaleIndex = -1);
void lockPanePosition(const void* pPane);
void skipPaneInterp(const void* pPane);
void markPaneJump(const void* pPane, float transThreshold, float scaleRatio);
void setExplicitKey(unsigned key);
void setDrawScope(unsigned scope);
void clearDrawScope();
void setMatrixInterpSuppressed(bool suppressed);

void restoreDrawState(void* pObject, unsigned size);
float resolveAnmFrame(const void* pAnm, float frame);
void setPanePolicy(const void* pPane, float transThreshold, float scaleRatio);
void setPaneTreePolicy(J2DPane* pRoot, float transThreshold, float scaleRatio);
void setPaneLockPolicy(const void* pPane, bool lock = true);
void forgetPane(const void* pPane);

void beginEmitterDraw(JPABaseEmitter* pEmitter);
void endEmitterDraw();

}  // namespace cr::interp
