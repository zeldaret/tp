#pragma once

#ifndef D_MENU_CUSTOM_SETTINGS_H
#define D_MENU_CUSTOM_SETTINGS_H

#include "cr/menu/menu_model.hpp"
#include "cr/input/dpad.hpp"
#include "d/d_select_cursor.h"
#include "d/d_pane_class.h"
#include "d/d_meter_haihai.h"
#include "d/d_lib.h"
#include "d/d_file_sel_warning.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "JSystem/J2DGraph/J2DPicture.h"
#include "JSystem/J2DGraph/J2DAnmLoader.h"
#include "JSystem/JKernel/JKRArchive.h"
#include "m_Do/m_Do_dvd_thread.h"
#include <string>
#include <vector>
#include <array>

static constexpr int CONFIRM_REVERT_FRAMES = 300;
static constexpr int INPUT_HOLD_DELAY      = 20;
static constexpr int INPUT_HOLD_REPEAT     = 10;

static constexpr int VALUE_SLIDE_FRAMES  = 5;
static constexpr int LIST_SLIDE_FRAMES   = 6;
static constexpr f32 LIST_SLIDE_DISTANCE = 56.0f; // again dont ask, this just looks the best

struct ListTransitionState {
    f32 frames = 0.0f;
    int dir    = 0;
};

struct ValueSlideState {
    int slot   = -1;
    f32 frames = 0.0f;
    int dir    = 0;
    std::string label;
};

static constexpr int REBIND_BLOCK_FRAMES = 10;
static constexpr int REBIND_REVERT_FRAMES = CONFIRM_REVERT_FRAMES - REBIND_BLOCK_FRAMES;
struct RebindState {
    bool active         = false;
    int action          = -1;
    int slot            = 0;
    RebindSource source = RebindSource::Any;
    float timeoutFrames = REBIND_REVERT_FRAMES;
    float guardFrames   = REBIND_BLOCK_FRAMES;
};

enum class MenuStatus : u8 {
    Opening,
    Active,
    Confirm,
    Rebind,
    Closing,
    Done,
};

enum class ConfirmSel : u8 {
    Yes = 0,
    No  = 1,
};

struct ConfirmState {
    bool open          = false;
    ConfirmSel selection   = ConfirmSel::Yes;
    float revertFrames  = CONFIRM_REVERT_FRAMES;

    int snapshotInt  = 0;
    float snapshotFloat = 0.0f;
    bool snapshotBool = false;
    int optionIdx    = -1;
};

struct SliderInputState {
    float holdTimer = 0.0f;
    int dir         = 0;
};

class dMenu_Slider {
public:
    dMenu_Slider();
    void draw(f32 alphaRate);

    void initSliderPos() {
        f32 distFromStart = mpCircle->getPosX() - mInitPosX;
        mpCircle->translate(mpCircle->getTranslateX() - distFromStart, mpCircle->getTranslateY());
        mHasSetSliderPos = false;
        mDrawLine = false;
    }
    f32 normalizeScale(f32 i_value, f32 i_initMin, f32 i_initMax, f32 i_normalMin, f32 i_normalMax) {
        return (i_value - i_initMin) / (i_initMax - i_initMin) * (i_normalMax - i_normalMin) + i_normalMin;
    }
    void setSliderPos(float i_variable) {
        f32 factor = normalizeScale(i_variable, mSettingMin, mSettingMax, 0, 100);
        f32 trackSpan = mLineWidth > 0.0f ? mLineWidth : 120.0f;
        f32 desiredOffset = (trackSpan / 100.0f) * factor;
        f32 currentOffset = mpCircle->getPosX() - mInitPosX;
        f32 delta         = desiredOffset - currentOffset;
        mpCircle->translate(mpCircle->getTranslateX() + delta, mpCircle->getTranslateY());
        mpCircle->show();
        mHasSetSliderPos = true;
        mDrawLine        = true;
    }

    CPaneMgr* mpCircle;
    J2DPicture* mpBlackLine;
    Vec mSliderArrowPosL;
    Vec mSliderArrowPosR;
    f32 mLineX;
    f32 mLineY;
    f32 mLineWidth;
    f32 mShiftApplied = 0.0f;
    f32 mInitPosX;
    bool mHasSetSliderPos;
    bool mDrawLine;
    float mSettingMin;
    float mSettingMax;
};

class dMenuCust_Settings_c : public dDlst_base_c {
public:
    dMenuCust_Settings_c(JKRArchive* i_archive, STControl* i_stick);
    ~dMenuCust_Settings_c();
    
    void _prepare();
    bool _open();
    void _move();
    void _draw();
    void _close();
    void _delete();

    [[nodiscard]] bool isSync() const { return mpMount == nullptr || mpMount->sync() != 0; }
    [[nodiscard]] bool isDone() const { return mStatus == MenuStatus::Done; }
    [[nodiscard]] bool isOpening() const { return mStatus == MenuStatus::Opening; }
    [[nodiscard]] int getQuitStatus() const {
        switch (mStatus) {
            case MenuStatus::Opening: return 1;
            case MenuStatus::Active:  return 2;
            case MenuStatus::Confirm: return 2;
            case MenuStatus::Rebind:  return 2;
            case MenuStatus::Closing: return 3;
            case MenuStatus::Done:    return 3;
        }
        return 0;
    }

    void setDraw();
    void setFade(f32 fade);
    virtual void draw() override { _draw(); }

private:
    void _create();
    void screenSet();
    void initialize();

    std::vector<NavFrame> mNavStack;

    void navPush(int categoryIdx);
    void navPop();

    [[nodiscard]] NavFrame&       activeFrame()       { return mNavStack.back(); }
    [[nodiscard]] const NavFrame& activeFrame() const { return mNavStack.back(); }

    [[nodiscard]] bool atCategoryList() const {
        const auto& list = *activeFrame().categoryList;
        if (list.empty()) return true;
        return std::holds_alternative<MenuCategory>(list[0]);
    }

    [[nodiscard]] const std::vector<MenuItem>& activeOptionList() const;
    [[nodiscard]] int activeCategoryOptionIdx() const;
    [[nodiscard]] const MenuOption& activeOption() const;

    void cursorUp();
    void cursorDown();
    void cursorJumpUp();
    void cursorJumpDown();

    [[nodiscard]] int visibleListCount() const;

    void startListTransition(int dir);
    void updateListTransition();
    void startValueSlide(int dir, const std::string& previousLabel);
    void updateValueSlide();
    void finishValueSlide();
    void setNeighborText(int slot, int firstPane, const char* text);
    [[nodiscard]] bool navUp()    const { return mpStick->checkUpTrigger()    || cr::input::dpad::isHeld(cr::input::dpad::DPAD_UP);    }
    [[nodiscard]] bool navDown()  const { return mpStick->checkDownTrigger()  || cr::input::dpad::isHeld(cr::input::dpad::DPAD_DOWN);  }
    [[nodiscard]] bool navLeft()  const { return mpStick->checkLeftTrigger()  || cr::input::dpad::isHeld(cr::input::dpad::DPAD_LEFT);  }
    [[nodiscard]] bool navRight() const { return mpStick->checkRightTrigger() || cr::input::dpad::isHeld(cr::input::dpad::DPAD_RIGHT); }

    void processInput();
    void processCategoryListInput();
    void processOptionListInput();


    void closeRebindDialog(bool accepted);
    void openRebindDialog(const MenuOption& opt);
    void processRebindInput();
    void updateRebindText();

    int  applyOptionChange(const MenuOption& opt, int dir);
    void openConfirmDialog(int optionIdx, int oldIntVal, float oldFloatVal, bool oldBoolVal);

    void processConfirmInput();
    void tickConfirmCountdown();

    void revertConfirmChange();
    void acceptConfirmChange();

    void updateSliderHold(int dir);
    void resetSliderHold();
    void modifyInputAcceleration(s16 accelStep, s16 accelPrewait, s16 repeatDelayX);

    void setRowVisible(int slot, bool visible);
    void updateAllSlotText();
    void updateSlotText(int slot, const MenuOption* opt, bool isCategory);
    void updateCursorPos();
    void updateConfirmText();
    void drawArrows();
    void applyFade();
    void screenSetDoIcon();

    void scaleForAspect();

    void seCursor()  const;
    void seChange()  const;
    void seConfirm() const;
    void seBack()    const;

    MenuStatus mStatus = MenuStatus::Opening;
    ConfirmState mConfirm;
    SliderInputState mSliderInput;

    JKRArchive* mpArchive    = nullptr;
    mDoDvdThd_mountArchive_c* mpMount = nullptr;

    J2DScreen*  mpBackScreen    = nullptr;
    J2DScreen*  mpScreen        = nullptr;
    J2DScreen*  mpTextScreen    = nullptr;
    J2DScreen*  mpShadowScreen  = nullptr;
    J2DScreen*  mpSelectScreen  = nullptr;

    J2DScreen*  mpSliderScreen  = nullptr;


    J2DScreen*  mpIconScreen    = nullptr;
    J2DPane*    mpButtonsParent = nullptr;
    CPaneMgr*   mpButtonAB[2];
    CPaneMgr*   mpButtonText[2];
    J2DTextBox* mpAButtonString[5];
    J2DTextBox* mpBButtonString[5];

    dMenu_Slider* mpMenuSlider[MENU_VISIBLE_SLOTS]    = {};
    Vec           mArrowPosL[MENU_VISIBLE_SLOTS]      = {};
    Vec           mArrowPosR[MENU_VISIBLE_SLOTS]      = {};

    bool setupSlider();
    void initSliderGeometry();

    J2DPicture* mpBlackTex     = nullptr;

    dSelect_cursor_c* mpDrawCursor = nullptr;


    std::array<CPaneMgr*,    MENU_VISIBLE_SLOTS> mpMenuBarPane       = {};
    std::array<CPaneMgr*,    MENU_VISIBLE_SLOTS> mpMenuSelBackPane    = {};
    std::array<CPaneMgr*,    MENU_VISIBLE_SLOTS> mpMenuBarShadowPane  = {};
    std::array<CPaneMgr*,    MENU_VISIBLE_SLOTS> mpMenuBarTextPane    = {};
    std::array<f32, MENU_VISIBLE_SLOTS> mRowScale = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
    std::array<J2DPicture*,  MENU_VISIBLE_SLOTS> mpMenuBarFrame       = {};

    std::array<std::array<J2DTextBox*, 2>, MENU_VISIBLE_SLOTS> mpLabelTb  = {};
    std::array<std::array<J2DTextBox*, 2>, MENU_VISIBLE_SLOTS> mpValueTb  = {};

    std::array<J2DTextBox*, 2> mpHeaderTb = {};

    std::array<std::array<f32, 2>, MENU_VISIBLE_SLOTS> mValueBaseX = {};
    std::array<std::array<J2DTextBox*, 4>, MENU_VISIBLE_SLOTS> mpValueNeighborTb = {};
    std::array<std::array<f32, 4>, MENU_VISIBLE_SLOTS> mValueNeighborBaseX = {};
    ValueSlideState mValueSlide;
    f32 mFade = 1.0f;
    f32 mListAlpha = 1.0f;
    ListTransitionState mListTransition;
    std::array<std::array<f32, 2>, 5> mParentBase = {};
    bool mClosed = false;
    bool mSettingsChanged = false;
    int mSettingsSubscription = 0;

    std::array<CPaneMgr*, MENU_VISIBLE_SLOTS> mpArrowL = {};
    std::array<CPaneMgr*, MENU_VISIBLE_SLOTS> mpArrowR = {};
    dMeterHaihai_c* mpMeterArrows  = nullptr;

    std::array<CPaneMgr*, 2> mpYesNoBase    = {};
    std::array<CPaneMgr*, 2> mpYesNoText    = {};
    std::array<CPaneMgr*, 2> mpYesNoCurWaku = {};

    J2DAnmTransform* mpYesNoMoveAnm           = nullptr;
    J2DAnmTransform* mpYesNoSelBaseAnm        = nullptr;
    J2DAnmTransform* mpYesNoUnselBaseAnm      = nullptr;
    J2DAnmColor* mpYesNoCurWakuColorAnm       = nullptr;
    J2DAnmTextureSRTKey* mpYesNoCurWakuTexAnm = nullptr;
    s16 mYesNoColorAnmFrame = 0;
    s16 mYesNoTexAnmFrame   = 0;
    f32 mYesNoMoveAnmFrame  = 0.0f;
    s16 mYesNoMoveAnmTarget = 0;

    dFile_warning_c* mpWarning = nullptr;

    STControl* mpStick = nullptr;

    JUtility::TColor mSelBlack,           mSelWhite;
    JUtility::TColor mUnselBlack,         mUnselWhite;
    JUtility::TColor mLabelSelBlack[2],   mLabelSelWhite[2];
    JUtility::TColor mLabelUnselBlack[2], mLabelUnselWhite[2];


    std::array<CPaneMgr*, 5> mpParent = {};
};

#endif