#include "interp_internal.hpp"

#include "cr/freecam/freecam.hpp"

namespace cr::interp::detail {

camera_process_class* findCamera() {
    if (dComIfGp_getWindowNum() == 0) {
        return nullptr;
    }

    return dComIfGp_getCamera(dComIfGp_getWindow(0)->getCameraID());
}

bool isMainView(camera_process_class* pCamera) {
    return pCamera != nullptr && std::memcmp(j3dSys.mViewMtx, pCamera->view.viewMtx, sizeof(Mtx)) == 0;
}

bool captureCamera(camera_process_class* pCamera, CameraPose& rOut) {
    decompose(&pCamera->view.invViewMtx[0][0], rOut.world);
    if (!rOut.world.rigid) {
        return false;
    }

    rOut.fovy = pCamera->view.fovy;
    return true;
}

bool isCameraCut(const CameraPose& rPrev, const CameraPose& rCur) {
    if (translationDistSq(rPrev.world, rCur.world) > kCameraJumpDist * kCameraJumpDist) {
        return true;
    }

    if (std::fabs(quatDot(rPrev.world.q, rCur.world.q)) < kCameraMinQuatDot) {
        return true;
    }

    return std::fabs(rCur.fovy - rPrev.fovy) > kCameraJumpFovy;
}

namespace {

    void backupCamera(State& rState, camera_process_class* pCamera) {
        view_class& rView = pCamera->view;
        CameraBackup& rBackup = rState.camera.backup;
        std::memcpy(rBackup.viewMtx, rView.viewMtx, sizeof(Mtx));
        std::memcpy(rBackup.invViewMtx, rView.invViewMtx, sizeof(Mtx));
        std::memcpy(rBackup.viewMtxNoTrans, rView.viewMtxNoTrans, sizeof(Mtx));
        std::memcpy(rBackup.projMtx, rView.projMtx, sizeof(Mtx44));
        std::memcpy(rBackup.projViewMtx, rView.projViewMtx, sizeof(Mtx44));
        std::memcpy(rBackup.sysViewMtx, j3dSys.mViewMtx, sizeof(Mtx));
        rBackup.eye = rView.lookat.eye;
        rBackup.center = rView.lookat.center;
        rBackup.fovy = rView.fovy;
    }

    void installView(State& rState, camera_process_class* pCamera, const Mtx world, float fovy) {
        view_class& rView = pCamera->view;
        const CameraBackup& rBackup = rState.camera.backup;

        Mtx view;
        cMtx_inverse(const_cast<MtxP>(world), view);

        std::memcpy(rView.invViewMtx, world, sizeof(Mtx));
        std::memcpy(rView.viewMtx, view, sizeof(Mtx));
        std::memcpy(rView.viewMtxNoTrans, view, sizeof(Mtx));
        rView.viewMtxNoTrans[0][3] = 0.0f;
        rView.viewMtxNoTrans[1][3] = 0.0f;
        rView.viewMtxNoTrans[2][3] = 0.0f;
        std::memcpy(j3dSys.mViewMtx, view, sizeof(Mtx));

        rView.lookat.eye.x = world[0][3];
        rView.lookat.eye.y = world[1][3];
        rView.lookat.eye.z = world[2][3];

        const float centerDist = (rBackup.center - rBackup.eye).abs();
        rView.lookat.center.x = world[0][3] - world[0][2] * centerDist;
        rView.lookat.center.y = world[1][3] - world[1][2] * centerDist;
        rView.lookat.center.z = world[2][3] - world[2][2] * centerDist;

        rView.fovy = fovy;
        if (rView.fovy != rBackup.fovy) {
            C_MTXPerspective(rView.projMtx, rView.fovy, rView.aspect, rView.near, rView.far);
#if WIDESCREEN_SUPPORT
            mDoGph_gInf_c::setWideZoomProjection(rView.projMtx);
#endif
        }
        cMtx_concatProjView(rView.projMtx, rView.viewMtx, rView.projViewMtx);

        rState.camera.applied = true;
    }

    void applyCamera(State& rState, camera_process_class* pCamera, float alpha) {
        const CameraPose& rPrev = rState.camera.track.prev;
        const CameraPose& rCur = rState.camera.track.cur;

        backupCamera(rState, pCamera);
        Mtx world;
        lerpXform(rPrev.world, rCur.world, alpha, &world[0][0]);
        installView(rState, pCamera, world, rPrev.fovy + (rCur.fovy - rPrev.fovy) * alpha);
    }

    void applyFreecam(State& rState, camera_process_class* pCamera) {
        view_class& rView = pCamera->view;
        backupCamera(rState, pCamera);
        cr::freecam::apply(rView);

        Mtx view;
        Mtx world;
        mDoMtx_lookAt(view, &rView.lookat.eye, &rView.lookat.center, &rView.lookat.up, rView.bank);
        cMtx_inverse(view, world);
        installView(rState, pCamera, world, rView.fovy);
        cr::freecam::apply(rView);
    }

    void restoreCamera(State& rState, camera_process_class* pCamera) {
        view_class& rView = pCamera->view;
        const CameraBackup& rBackup = rState.camera.backup;
        std::memcpy(rView.viewMtx, rBackup.viewMtx, sizeof(Mtx));
        std::memcpy(rView.invViewMtx, rBackup.invViewMtx, sizeof(Mtx));
        std::memcpy(rView.viewMtxNoTrans, rBackup.viewMtxNoTrans, sizeof(Mtx));
        std::memcpy(rView.projMtx, rBackup.projMtx, sizeof(Mtx44));
        std::memcpy(rView.projViewMtx, rBackup.projViewMtx, sizeof(Mtx44));
        std::memcpy(j3dSys.mViewMtx, rBackup.sysViewMtx, sizeof(Mtx));
        rView.lookat.eye = rBackup.eye;
        rView.lookat.center = rBackup.center;
        rView.fovy = rBackup.fovy;
        rState.camera.applied = false;
    }

}  // namespace

bool beginCameraDraw(State& rState, float alpha) {
    camera_process_class* pCamera = findCamera();
    const CameraState& rCamera = rState.camera.track;
    if (pCamera != nullptr && cr::freecam::active()) {
        applyFreecam(rState, pCamera);
        return true;
    }
    const bool cameraInterp =
        pCamera != nullptr && rCamera.cam == pCamera && rCamera.curValid && rCamera.prevValid && !rCamera.cut && rCamera.curTick == rState.tick;

    if (cameraInterp) {
        applyCamera(rState, pCamera, alpha);
    }
    return cameraInterp;
}

void endCameraDraw(State& rState) {
    if (!rState.camera.applied) {
        return;
    }

    camera_process_class* pCamera = findCamera();
    if (pCamera != nullptr) {
        restoreCamera(rState, pCamera);
    }
    rState.camera.applied = false;
}

void captureCameraTick(State& rState) {
    const uint32_t tick = rState.tick;
    CameraState& rCamera = rState.camera.track;
    camera_process_class* pCamera = findCamera();

    CameraPose next;
    if (pCamera == nullptr || !captureCamera(pCamera, next)) {
        rCamera.curValid = false;
        rCamera.prevValid = false;
        rCamera.cam = nullptr;
        return;
    }

    if (rCamera.curValid && rCamera.cam == pCamera && rCamera.curTick + 1 == tick) {
        rCamera.prev = rCamera.cur;
        rCamera.prevValid = true;
    } else {
        rCamera.prevValid = false;
    }

    rCamera.cur = next;
    rCamera.curValid = true;
    rCamera.curTick = tick;
    rCamera.cam = pCamera;
    rCamera.cut = rCamera.prevValid && isCameraCut(rCamera.prev, rCamera.cur);
}

void captureTrimTick(State& rState) {
    TrimState& rTrim = rState.camera.trim;
    const uint32_t tick = rState.tick;

    if (dComIfGp_getWindowNum() == 0) {
        rTrim.curValid = false;
        rTrim.prevValid = false;
        return;
    }

    const scissor_class* pScissor = dComIfGp_getWindow(0)->getScissor();
    rTrim.prevValid = rTrim.curValid && rTrim.curTick + 1 == tick;
    rTrim.prevTop = rTrim.curTop;
    rTrim.prevBottom = rTrim.curBottom;
    rTrim.curTop = pScissor->y_orig;
    rTrim.curBottom = pScissor->y_orig + pScissor->height;
    rTrim.curValid = true;
    rTrim.curTick = tick;
}

void beginTrimDraw(State& rState, float alpha) {
    TrimState& rTrim = rState.camera.trim;
    if (!rTrim.prevValid || rTrim.curTick != rState.tick || dComIfGp_getWindowNum() == 0) {
        return;
    }

    scissor_class* pScissor = dComIfGp_getWindow(0)->getScissor();
    rTrim.backupTop = pScissor->y_orig;
    rTrim.backupHeight = pScissor->height;

    const float top = rTrim.prevTop + (rTrim.curTop - rTrim.prevTop) * alpha;
    const float bottom = rTrim.prevBottom + (rTrim.curBottom - rTrim.prevBottom) * alpha;
    pScissor->y_orig = top;
    pScissor->height = bottom - top;
    rTrim.applied = true;
}

void endTrimDraw(State& rState) {
    TrimState& rTrim = rState.camera.trim;
    if (!rTrim.applied) {
        return;
    }

    rTrim.applied = false;
    if (dComIfGp_getWindowNum() == 0) {
        return;
    }

    scissor_class* pScissor = dComIfGp_getWindow(0)->getScissor();
    pScissor->y_orig = rTrim.backupTop;
    pScissor->height = rTrim.backupHeight;
}

}  // namespace cr::interp::detail
