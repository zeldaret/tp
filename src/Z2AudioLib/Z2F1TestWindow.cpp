#include "Z2AudioLib/Z2F1TestWindow.h"
#include "JSystem/JUtility/JUTGamePad.h"
#include "JSystem/JAHostIO/JAHioMessage.h"
#include "JSystem/JAudio2/JASAudioThread.h"
#include "JSystem/JKernel/JKRHeap.h"
#include "Z2AudioLib/Z2Audience.h"

f32 sF1_Diff = 0.01f;
f32 sF1_i = 0.1f;
f32 sF1_Geta = 0.2f;
s32 sF1_Frame = 200;
f32 sF1_Pitch_Width = 0.2f;
f32 sF1_Pan_Width;

f32 sGraphScale = 1.0f;
f32 ymod = 1.0f;

// array necessary to force into sdata2?
const f32 GRAPH_OFFSET_X[] = {20.0f};
const f32 GRAPH_OFFSET_Y[] = {100.0f};

Z2F1TestWindow::Z2F1TestWindow() : JAWWindow("Z2F1TestWindow", 500, 450) {
    field_0x3f0 = tau(sF1_i);
    field_0x3f4 = tau(field_0x3f0);
    field_0xbc8 = (((getWidth() - 30.0f) - GRAPH_OFFSET_X[0]) / 2) + GRAPH_OFFSET_X[0];
    mCurX2 = field_0xbc8 + 200;
    field_0xbd0 = 0;
    field_0xbd4 = 0.005091973f;

    for (u16 i = 0; i < 500; i++) {
        field_0x3f8[i] = 0.0f;
    }
}

void Z2F1TestWindow::onDraw(JAWGraphContext* pCtx) {
    u8 var_r27 = 0;
    if (field_0xbd0 != 0)
        var_r27 = 2;

    pCtx->color(0xFF >> var_r27, 0x40 >> var_r27, 0x40 >> var_r27, 0xFF);
    pCtx->print(1, 0, "param Diff: %.3f", sF1_Diff);
    pCtx->print(1, 1, "param i   : %.3f", sF1_i);
    pCtx->print(1, 2, "param geta: %.3f", sF1_Geta);
    pCtx->print(1, 3, "param frame: %d", sF1_Frame);
    pCtx->print(1, 4, "mCurX2: %d", mCurX2);
    pCtx->print(1, 5, "param threshold: %.10f", field_0xbd4);

    pCtx->color(0xFF >> var_r27, 0xFF >> var_r27, 0xFF >> var_r27, 0xFF);
    pCtx->print(1, 6, "1/f Value : %.6f", field_0x3f8[field_0xbc8]);

    pCtx->color(0x19, 0xC8, 0x4B, 0xFF);
    pCtx->print(22, 0, "<OPERATION>");
    pCtx->print(22, 1, "MainStick  : Move Bar L");
    pCtx->print(22, 2, "Button Y   : Reset");
    pCtx->print(22, 3, "Button S/P : Pause");
    pCtx->print(22, 4, "SubStick   : Move Bar R");

    pCtx->color(0xFF, 0x00, 0x00, 0xFF);
    pCtx->print(22, 6, "%s", field_0xbd0 ? "PAUSE ON" : "");

    f32 var_f30 = getWidth() - 30.0f;
    f32 var_f31 = getHeight() - 50.0f;

    pCtx->color(0x40, 0x40, 0x40, 0xFF);
    pCtx->fillBox(JGeometry::TBox2<f32>(GRAPH_OFFSET_X[0], GRAPH_OFFSET_Y[0], var_f30, var_f31));

    pCtx->color(0x00, 0xFF, 0x00, 0xFF);
    pCtx->line(JGeometry::TVec2<f32>(GRAPH_OFFSET_X[0], GRAPH_OFFSET_Y[0]),
               JGeometry::TVec2<f32>(GRAPH_OFFSET_X[0], var_f31));
    pCtx->line(JGeometry::TVec2<f32>(GRAPH_OFFSET_X[0], var_f31),
               JGeometry::TVec2<f32>(var_f30, var_f31));

    pCtx->color(0x40, 0xFF, 0x40, 0xFF);
    pCtx->line(JGeometry::TVec2<f32>((f32)field_0xbc8 + GRAPH_OFFSET_X[0], GRAPH_OFFSET_Y[0]),
               JGeometry::TVec2<f32>((f32)field_0xbc8 + GRAPH_OFFSET_X[0], var_f31));

    pCtx->color(0x80, 0xFF, 0x80, 0xFF);
    pCtx->line(JGeometry::TVec2<f32>((f32)mCurX2 + GRAPH_OFFSET_X[0], GRAPH_OFFSET_Y[0]),
               JGeometry::TVec2<f32>((f32)mCurX2 + GRAPH_OFFSET_X[0], var_f31));

    pCtx->color(0xFF, 0x40, 0x40, 0xFF);
    JGeometry::TVec2<f32> sp50(0);
    JGeometry::TVec2<f32> sp48(0);

    for (u16 i = 0; i < 500; i++) {
        sp48.x = (f32)i + GRAPH_OFFSET_X[0];
        sp48.y = (sGraphScale - field_0x3f8[i]) * (1.0f - sF1_Geta) * ((var_f31 - GRAPH_OFFSET_Y[0]) + sF1_Geta) + GRAPH_OFFSET_Y[0];

        if (i != 0) {
            pCtx->line(sp50, sp48);
        }

        sp50 = sp48;
    }
}

void Z2F1TestWindow::frameWork() {
    if (field_0xbd0 == 0) {
        for (u16 i = 0; i < 499; i++) {
            field_0x3f8[i] = field_0x3f8[i + 1];
        }

        field_0x3f8[499] = calcF1();
    }
}

f32 Z2F1TestWindow::calcF1() {
    if (field_0x3f0 < field_0x3f4) {
        field_0x3f0 += sF1_Diff;
        if (field_0x3f0 < field_0x3f4) {
            return field_0x3f0;
        }
    } else {
        field_0x3f0 -= sF1_Diff;
        if (field_0x3f0 > field_0x3f4) {
            return field_0x3f0;
        }
    }

    field_0x3f0 = field_0x3f4;
    field_0x3f4 = tau(field_0x3f0);
    return field_0x3f0;
}

void Z2F1TestWindow::onPadProc(const JUTGamePad& pad) {
    field_0xbc8 += pad.getMainStickX() * ((pad.getAnalogL() * 0.1f) + 1.0f);
    mCurX2      += pad.getSubStickX()  * ((pad.getAnalogL() * 0.1f) + 1.0f);

    if (field_0xbc8 < 0)
        field_0xbc8 = 0;
    else if (field_0xbc8 > 499)
        field_0xbc8 = 499;

    if (mCurX2 < 0)
        mCurX2 = 0;
    else if (mCurX2 > 499)
        mCurX2 = 499;
}

f32 Z2F1TestWindow::tau(f32 x) {
    f32 var_f31 = x + (x * x);

    if (var_f31 > ymod) {
        var_f31 -= ymod;
        if (x < field_0xbd4) {
            var_f31 += field_0xbd4;
        }
        return var_f31;
    }

    if (x < field_0xbd4) {
        var_f31 += field_0xbd4;
    }

    return var_f31;
}

f32 Z2F1TestWindow::calcThreshold(int param_0) {
    Z2F1TestWindow window;

    if (param_0 < 2)
        param_0 = 2;

    window.setValue(5.960465E-8f, 0.0f);

    int i;
    for (i = 0; i < 0xF38FD1; i++) {
        window.calcNoise();

        if (i + param_0 >= 0xF38FD1) {
            return window.getRawX();
        }
    }

    return 0.0f;
}

f32 Z2F1TestWindow::getRawX() const {
    return field_0x3f0;
}

f32 Z2F1TestWindow::calcNoise() {
    field_0x3f0 = field_0x3f4;
    field_0x3f4 = tau(field_0x3f0);
    return field_0x3f0;
}

void Z2F1TestWindow::setValue(f32 param_1, f32 param_2) {
    field_0x3f0 = param_1;
    field_0x3f4 = param_1;
    field_0xbd4 = param_2;
}

void Z2F1TestWindow::onTrigY(const JUTGamePad&) {
    for (u16 i = 0; i < 500; ++i)
        field_0x3f8[i] = 0.0f;

    field_0x3f0 = tau(sF1_i);
    field_0x3f4 = tau(field_0x3f0);
    field_0xbd4 = calcThreshold(sF1_Frame);
}

void Z2F1TestWindow::onTrigMenu(const JUTGamePad&) {
    if (field_0xbd0)
        field_0xbd0 = 0;
    else
        field_0xbd0 = 1;
}

Z2F1SwingTestNode::Z2F1SwingTestNode()
    : JAHFrameNode("1/fゆらぎテスト"), field_0xc48(-1, NULL), field_0xcd0(-1, NULL) {
    appendVirNode(&field_0xc48);
    appendVirNode(&field_0xcd0);
    mModulateVolume = 0;
    mModulatePitch = 0;
    mModulatePan = 0;
    mModulateDolby = 0;
    field_0xd5c = 0.5f;
    field_0xd60 = 0.5f;
    field_0xd64 = 0.5f;
    field_0xd68 = 0.5f;
}

void Z2F1SwingTestNode::message(JAHControl& ctrl) {
    ctrl.makeComment("--1/fゆらぎテスト--", 0, 5, 0);
    ctrl.indent(1);
    ctrl.makeSlider("Diff値", &sF1_Diff, 0.0, 0.1, 0);
    ctrl.makeSlider("i値", &sF1_i, 0.0f, 1.0f, 0);
    ctrl.makeSlider("Geta値", &sF1_Geta, 0.0f, 1.0f, 0);
    ctrl.makeSlider("frame値", &sF1_Frame, 2, 200, 0);
    ctrl.returnY(1);
    ctrl.makeCheckBox("ボリューム変調", &mModulateVolume, 1, false, 0);
    ctrl.makeCheckBox("ピッチ変調", &mModulatePitch, 1, false, 0);
    ctrl.makeSlider("Pitch ゆらぎ幅", &sF1_Pitch_Width, 0.0f, 1.0f, 0);
    ctrl.makeCheckBox("パン変調", &mModulatePan, 1, false, 0);
    ctrl.makeSlider("パン移動幅", &sF1_Pan_Width, 0.0f, 1.0f, 0);
    ctrl.makeCheckBox("ドルビー変調", &mModulateDolby, 1, false, 0);
}

void Z2F1SwingTestNode::onFrame() {
    f32 fVar1 = 1.0;
    f32 fVar2 = getValue() * (1.0f - sF1_Geta) + sF1_Geta;
    f32 fVar3 = getValue2() * (1.0f - sF1_Geta) + sF1_Geta;
    if (field_0xc48.unk40.isSoundAttached() && field_0xcd0.unk40.isSoundAttached()) {
        fVar1 = 0.5f;
        field_0xc48.unk40->getAuxiliary().moveVolume(fVar2 * fVar1, 0);
        field_0xcd0.unk40->getAuxiliary().moveVolume(fVar3 * fVar1, 0);
    } else if (field_0xc48.unk40.isSoundAttached()) {
        fVar1 = 1.0f;
        field_0xc48.unk40->getAuxiliary().moveVolume(fVar2 * fVar1, 0);
    } else if (field_0xcd0.unk40.isSoundAttached()) {
        fVar1 = 1.0f;
        field_0xcd0.unk40->getAuxiliary().moveVolume(fVar3 * fVar1, 0);
    }

    if (field_0xc48.unk40.isSoundAttached()) {
        if (mModulateVolume)
            field_0xc48.unk40->getAuxiliary().moveVolume(fVar3 * fVar1, 0);
        else
            field_0xc48.unk40->getAuxiliary().moveVolume(0.5f, 0);

        if (mModulatePitch)
            field_0xc48.unk40->getAuxiliary().movePitch(
                getValue() * sF1_Pitch_Width + (1.0f - sF1_Pitch_Width), 0);
        else
            field_0xc48.unk40->getAuxiliary().movePitch(1.0f, 0);

        if (mModulatePan)
            field_0xc48.unk40->getAuxiliary().movePan(0.5f - getValue() * sF1_Pan_Width / 2, 0);
        else
            field_0xc48.unk40->getAuxiliary().movePan(0.5f, 0);

        if (mModulateDolby)
            field_0xc48.unk40->getAuxiliary().moveDolby(fVar3, 0);
        else
            field_0xc48.unk40->getAuxiliary().moveDolby(0.0f, 0);
    } else if (field_0xcd0.unk40.isSoundAttached()) {
        if (mModulateVolume)
            field_0xcd0.unk40->getAuxiliary().moveVolume(fVar3 * fVar1, 0);
        else
            field_0xcd0.unk40->getAuxiliary().moveVolume(0.5f, 0);

        if (mModulatePitch)
            field_0xcd0.unk40->getAuxiliary().movePitch(
                getValue2() * sF1_Pitch_Width + (1.0f - sF1_Pitch_Width), 0);
        else
            field_0xcd0.unk40->getAuxiliary().movePitch(1.0f, 0);

        if (mModulatePan)
            field_0xcd0.unk40->getAuxiliary().movePan(0.5f + getValue2() * sF1_Pan_Width / 2, 0);
        else
            field_0xcd0.unk40->getAuxiliary().movePan(0.5f, 0);

        if (mModulateDolby)
            field_0xcd0.unk40->getAuxiliary().moveDolby(fVar3, 0);
        else
            field_0xcd0.unk40->getAuxiliary().moveDolby(0.0f, 0);
    }
}

f32 Z2F1TestWindow::getValue2() {
    return field_0x3f8[mCurX2];
}

f32 Z2F1TestWindow::getValue() {
    return field_0x3f8[field_0xbc8];
}

Z2AudSettingView::Z2AudSettingView() : JAWWindow("Z2AudSettingView", 400, 300) {}

void Z2AudSettingView::onDraw(JAWGraphContext* param_1) {
    const Z2AudioCamera* this_00 = Z2GetAudience()->getAudioCamera(0);
    Z2Audience3DSetting* pfVar2 = Z2GetAudience()->getSetting();
    int l = 0;
    param_1->print(0, l++, "<SETTING>");
    param_1->print(0, l++, "far  dist    %.3f", pfVar2->field_0x0[0]);
    param_1->print(0, l++, "near dist    %.3f", pfVar2->field_0x3c);
    param_1->print(0, l++, "frontDolbyZ  %.3f", pfVar2->field_0x44);
    param_1->print(0, l++, "behindDolbyZ %.3f", pfVar2->field_0x48);
    param_1->print(0, l++, "centerDolby  %.3f", pfVar2->field_0x4c);
    ++l;
    param_1->print(0, l++, "<AUD CAMERA>");
    param_1->print(0, l++, "CamDist %.3f", this_00->getCamDist());
    param_1->print(0, l++, "vel.x        %.3f", this_00->getVel()->x);
    param_1->print(0, l++, "vel.y        %.3f", this_00->getVel()->y);
    param_1->print(0, l++, "vel.z        %.3f", this_00->getVel()->z);
    param_1->print(0, l++, "TargetVolume %.3f", this_00->getTargetVolume());
    param_1->print(0, l++, "VolCenterZ   %.3f", this_00->getVolCenterZ());
    param_1->print(0, l++, "DolbyCenterZ %.3f", this_00->getDolbyCenterZ());
    param_1->print(0, l++, "getFovySin   %.3f", this_00->getFovySin());
}

void Z2DSPCheck::onDraw(JAWGraphContext* param_1) {
    u8* puVar1 = (u8*)JKRHeap::getAltAramStartAdr();
    DCInvalidateRange(puVar1, 0x20);
    int l = 0;
    param_1->print(0, l++, "<DISP INFO>");
    param_1->print(0, l++, "VARAM_TOP     %08X", puVar1);
    param_1->print(0, l++, "DSP state     %04X", *(u16*)(puVar1 + 0));
    param_1->print(0, l++, "DSP channel   %04X", *(u8*)(puVar1 + 2));
    param_1->print(0, l++, "DSP sub-fr    %04X", *(u8*)(puVar1 + 3));
    param_1->print(0, l++, "DSP cmd wr    %04X", *(u16*)(puVar1 + 4));
    param_1->print(0, l++, "DSP sub-rd    %04X", *(u16*)(puVar1 + 6));
    param_1->print(0, l++, "DSP cmd rest  %04X", *(u16*)(puVar1 + 8));
    l++;
    param_1->print(0, l++, "<CPU AUDIO THREAD INFO>");
    param_1->print(0, l++, "DSPSyncCount   %2d", JASAudioThread::getDSPSyncCount());
}
