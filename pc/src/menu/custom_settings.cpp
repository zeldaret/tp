#include "cr/interp/interp.hpp"
#include <algorithm>
#include <cstdio>

#include <SDL3/SDL_scancode.h>

#include "JSystem/JKernel/JKRMemArchive.h"
#include "JSystem/JKernel/JKRHeap.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "JSystem/J2DGraph/J2DPicture.h"
#include "JSystem/JKernel/JKRArchive.h"
#include "JSystem/JKernel/JKRFileLoader.h"

#include "cr/core/render/render.hpp"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_graphic.h"
#include "m_Do/m_Do_controller_pad.h"
#include "m_Do/m_Do_dvd_thread.h"
#include "d/d_menu_window.h"
#include "d/d_com_inf_game.h"
#include "d/d_meter2_info.h"
#include "d/d_lib.h"
#include "d/d_meter_HIO.h"

#include "Z2AudioLib/Z2SeMgr.h"
#include "Z2AudioLib/Z2AudioMgr.h"
#include "cr/core/settings/settings.hpp"
#include "rainfall/input/backend/input_backend.h"

#include "cr/core/render/ortho.hpp"
#include "cr/menu/custom_settings.hpp"
#include "cr/core/config/config.hpp"

#include "cr/utility/log.hpp"

CR_FILENAME_LOGGER();

dMenu_Slider::dMenu_Slider() {
    ResTIMG* timg = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG', "tt_block8x8.bti");
    mpBlackLine = new J2DPicture(timg);
    mpBlackLine->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(0, 0, 0, 0xff));
    mHasSetSliderPos = false;
    mDrawLine = false;
    mSettingMin = 0;
    mSettingMax = 100;
}

void dMenu_Slider::draw(f32 alphaRate) {
    if (mDrawLine) {
        mpBlackLine->setAlpha(static_cast<u8>(0xFF * alphaRate));
        const bool wide = mDoGph_gInf_c::isWide();
        const f32 extend = wide ? 10.0f : 0.0f; // awesome 10 pixel left extention for the slider
        mpBlackLine->draw(mLineX - extend, mLineY, mLineWidth * (wide ? 1.23f : 1.0f) + extend, 2.0f, false, false, false); // line width
    }
}

static bool sCommittingOption = false;

static void commitOption(const MenuOption& opt, float newVal) {
    const void* target = opt.boolPtr  ? static_cast<const void*>(opt.boolPtr)
                       : opt.valuePtr ? static_cast<const void*>(opt.valuePtr)
                                      : static_cast<const void*>(opt.fvaluePtr);
    if (target != nullptr) {
        sCommittingOption = true;
        cr::settings::commit(target);
        sCommittingOption = false;
    } else if (opt.onChange) {
        opt.onChange(newVal);
    }
}

static constexpr u64 TAG_FLAME[MENU_VISIBLE_SLOTS] = {
    J2D_TAG("flame_00"), J2D_TAG("flame_01"), J2D_TAG("flame_02"),
    J2D_TAG("flame_03"), J2D_TAG("flame_04"), J2D_TAG("flame_05"),
};
static constexpr u64 TAG_LABEL[MENU_VISIBLE_SLOTS] = {
    J2D_TAG("fenu_t0"),  J2D_TAG("fenu_t1"),  J2D_TAG("fenu_t2"),
    J2D_TAG("fenu_t3"),  J2D_TAG("fenu_t4"),  J2D_TAG("fenu_t5"),
};
static constexpr u64 TAG_LABEL_SHADOW[MENU_VISIBLE_SLOTS] = {
    J2D_TAG("fenu_t0s"), J2D_TAG("fenu_t1s"), J2D_TAG("fenu_t2s"),
    J2D_TAG("fenu_t3s"), J2D_TAG("fenu_t4s"), J2D_TAG("fenu_t5s"),
};
static constexpr u64 TAG_VALUE[MENU_VISIBLE_SLOTS] = {
    J2D_TAG("menut010"), J2D_TAG("menut110"), J2D_TAG("menut210"),
    J2D_TAG("menut315"), J2D_TAG("menut321"), J2D_TAG("menut510"),
};
static constexpr u64 TAG_VALUE_SHADOW[MENU_VISIBLE_SLOTS] = {
    J2D_TAG("menut0a9"), J2D_TAG("menut1a9"), J2D_TAG("menut2a9"),
    J2D_TAG("menut314"), J2D_TAG("menut320"), J2D_TAG("menut5a9"),
};
static constexpr u64 TAG_VALUE_NEIGHBORS[MENU_VISIBLE_SLOTS][4] = {
    { J2D_TAG("menut0a8"), J2D_TAG("menut0a7"), J2D_TAG("menut0a6"), J2D_TAG("menut0a5") },
    { J2D_TAG("menut1a8"), J2D_TAG("menut1a7"), J2D_TAG("menut1a6"), J2D_TAG("menut1a5") },
    { J2D_TAG("menut2a8"), J2D_TAG("menut2a7"), J2D_TAG("menut2a6"), J2D_TAG("menut2a5") },
    { J2D_TAG("menut313"), J2D_TAG("menut312"), J2D_TAG("menut311"), J2D_TAG("menut001") },
    { J2D_TAG("menut319"), J2D_TAG("menut318"), J2D_TAG("menut317"), J2D_TAG("menut316") },
    { J2D_TAG("menut5a8"), J2D_TAG("menut5a7"), J2D_TAG("menut5a6"), J2D_TAG("menut5a5") },
};
static constexpr int BACKGROUND_PARENT     = 1;
static constexpr int NEIGHBOR_PLUS_SHADOW  = 1;
static constexpr int NEIGHBOR_MINUS_SHADOW = 3;

static constexpr u64 TAG_MENU_N[MENU_VISIBLE_SLOTS] = {
    J2D_TAG("menu_n0"), J2D_TAG("menu_n1"), J2D_TAG("menu_n2"),
    J2D_TAG("menu_n3"), J2D_TAG("menu_n4"), J2D_TAG("menu_n5"),
};
static constexpr u64 TAG_LET_N[MENU_VISIBLE_SLOTS] = {
    J2D_TAG("let_00_n"), J2D_TAG("let_01_n"), J2D_TAG("let_02_n"),
    J2D_TAG("let_03_n"), J2D_TAG("let_04_n"), J2D_TAG("let_05_n"),
};
static constexpr u64 TAG_SHA[MENU_VISIBLE_SLOTS] = {
    J2D_TAG("sha_00_n"), J2D_TAG("sha_01_n"), J2D_TAG("sha_02_n"),
    J2D_TAG("sha_03_n"), J2D_TAG("sha_04_n"), J2D_TAG("sha_05_n"),
};
static constexpr u64 TAG_ARROW_L[MENU_VISIBLE_SLOTS] = {
    J2D_TAG("y_set_l0"), J2D_TAG("y_set_l1"), J2D_TAG("y_set_l2"),
    J2D_TAG("y_set_l3"), J2D_TAG("y_set_l4"), J2D_TAG("y_set_l5"),
};
static constexpr u64 TAG_ARROW_R[MENU_VISIBLE_SLOTS] = {
    J2D_TAG("y_set_r0"), J2D_TAG("y_set_r1"), J2D_TAG("y_set_r2"),
    J2D_TAG("y_set_r3"), J2D_TAG("y_set_r4"), J2D_TAG("y_set_r5"),
};

static constexpr u64 TAG_YES_BASE[2] = { J2D_TAG("w_no_m"),  J2D_TAG("w_yes_m") };
static constexpr u64 TAG_YES_TEXT[2] = { J2D_TAG("w_no_t"),  J2D_TAG("w_yes_t") };
static constexpr u64 TAG_YES_WAKU[2] = { J2D_TAG("w_no_n"),  J2D_TAG("w_yes_n") };

static constexpr u64 TAG_HEADER_MAIN   = J2D_TAG("t_t01");
static constexpr u64 TAG_HEADER_SHADOW = J2D_TAG("f_t00");

static JUtility::TColor COL_VALUE_SEL   = { 255, 255, 255, 255 };
static JUtility::TColor COL_VALUE_UNSEL = { 140, 140, 140, 255 };

static void hidePaneIfFound(J2DScreen* screen, u64 tag) {
    if (screen == nullptr) {
        return;
    }
    J2DPane* pane = screen->search(tag);
    if (pane != nullptr) {
        pane->hide();
    }
}

static bool setScreenPriorityWithFallback(J2DScreen* screen, const char* customRes,
                                          const char* vanillaRes, u32 priority,
                                          JKRArchive* archive) {
    if (screen->setPriority(customRes, priority, archive)) {
        return true;
    }
    LOG_WARN("[CustomSettings] missing {}; trying {}", customRes, vanillaRes);
    if (screen->setPriority(vanillaRes, priority, archive)) {
        return true;
    }
    LOG_ERROR("[CustomSettings] failed to load {} and {}", customRes, vanillaRes);
    return false;
}

dMenuCust_Settings_c::dMenuCust_Settings_c(JKRArchive* i_archive, STControl* i_stick)
    : mpStick(i_stick)
{
    mNavStack.push_back({.categoryList = &cr::menu::nativeItems(),
                         .categoryIdx = -1,
                         .cursorSlot = 0,
                         .scrollOffset = 0});
    mSettingsSubscription = cr::settings::subscribe([this](const cr::settings::Entry&) {
        if (!sCommittingOption)
            mSettingsChanged = true;
    });
}

dMenuCust_Settings_c::~dMenuCust_Settings_c() {
    cr::settings::unsubscribe(mSettingsSubscription);
}

static constexpr s16 STICK_NAV_REPEAT_DELAY_Y    = 4;
static constexpr s16 STICK_NAV_REPEAT_DELAY_X    = 4;
static constexpr s16 STICK_NAV_ACCEL_STEP        = 1;
static constexpr s16 STICK_NAV_ACCEL_PREWAIT     = 4;
static constexpr s16 STICK_NAV_FIRST_WAIT        = 7;
static constexpr f32 STICK_THRESHOLD             = 0.7f;
static constexpr f32 STICK_LOWER_THRESHOLD       = 0.4f;
static constexpr s16 STICK_DIAGONAL_SNAP_BIAS    = 0;
static constexpr s16 STICK_DEADZONE_WIDTH        = 0x2000;

static bool mSliderParamsApplied = false;

void dMenuCust_Settings_c::screenSetDoIcon() {
    static const u64 text_a_tag[5] = {
        MULTI_CHAR('atext1_1'), MULTI_CHAR('atext1_2'), MULTI_CHAR('atext1_3'), MULTI_CHAR('atext1_4'), MULTI_CHAR('atext1_5'),
    };
    static const u64 text_b_tag[5] = {
        MULTI_CHAR('btext1_1'), MULTI_CHAR('btext1_2'), MULTI_CHAR('btext1_3'), MULTI_CHAR('btext1_4'), MULTI_CHAR('btext1_5'),
    };

    mpIconScreen = new J2DScreen();
    mpIconScreen->setPriority("zelda_collect_soubi_do_icon_parts.blo", 0x20000, mpArchive);

    for (int i = 0; i < 2; i++) {
        mpButtonAB[i] = 0;
        mpButtonText[i] = 0;
    }

    dPaneClass_showNullPane(mpIconScreen);
    for (int i = 0; i < 5; i++) {
        mpAButtonString[i] = (J2DTextBox*)mpIconScreen->search(text_a_tag[i]);
        mpBButtonString[i] = (J2DTextBox*)mpIconScreen->search(text_b_tag[i]);
        mpAButtonString[i]->setFont(mDoExt_getMesgFont());
        mpBButtonString[i]->setFont(mDoExt_getMesgFont());
        mpAButtonString[i]->setString(0x20, "");
        mpBButtonString[i]->setString(0x20, "");
    }

    J2DPane* aTextN = mpIconScreen->search(MULTI_CHAR('a_text_n'));
    mpButtonsParent = aTextN ? aTextN->getParentPane() : NULL;
    cr::render::ortho::correctScale(mpButtonsParent);
}

void dMenuCust_Settings_c::modifyInputAcceleration(s16 accelStep, s16 accelPrewait, s16 repeatDelayX) {
    if (mpStick) {
        mpStick->setWaitParm(
            STICK_NAV_REPEAT_DELAY_Y, repeatDelayX,
            accelStep,                accelPrewait,
            STICK_THRESHOLD,          STICK_LOWER_THRESHOLD,
            STICK_DIAGONAL_SNAP_BIAS, STICK_DEADZONE_WIDTH);
        mpStick->setFirstWaitTime(STICK_NAV_FIRST_WAIT);
        mpStick->init();
    }
}

void dMenuCust_Settings_c::_prepare() {
    if (!mpMount) {
        mpMount = mDoDvdThd_mountArchive_c::create(
            "/res/Layout/optres.arc", 0, (JKRHeap*)mDoExt_getJ2dHeap());
    }
}


bool dMenuCust_Settings_c::_open() {
    _prepare();

    modifyInputAcceleration(STICK_NAV_ACCEL_STEP, STICK_NAV_ACCEL_PREWAIT, STICK_NAV_REPEAT_DELAY_X);

    if (mpMount->sync() != 0) {
        if (!dComIfGp_getOptionResArchive()) {
            dComIfGp_setOptionResArchive(mpMount->getArchive());
            mpArchive = dComIfGp_getOptionResArchive();
            delete mpMount;
            mpMount = nullptr;
            _create();
            if (mpScreen != nullptr) {
                mStatus = MenuStatus::Active;
            }
        }
    }

    return mStatus != MenuStatus::Opening;
}

void dMenuCust_Settings_c::_delete() {
    delete mpDrawCursor;   mpDrawCursor   = nullptr;
    delete mpWarning;      mpWarning      = nullptr;
    delete mpMeterArrows;  mpMeterArrows  = nullptr;
    delete mpBlackTex;     mpBlackTex     = nullptr;

    delete mpScreen;       mpScreen       = nullptr;
    delete mpBackScreen;   mpBackScreen   = nullptr;
    delete mpTextScreen;   mpTextScreen   = nullptr;
    delete mpShadowScreen; mpShadowScreen = nullptr;
    delete mpSelectScreen; mpSelectScreen = nullptr;
    delete mpSliderScreen; mpSliderScreen = nullptr;

    for (int i = 0; i < MENU_VISIBLE_SLOTS; i++) {
        delete mpMenuBarPane[i];      mpMenuBarPane[i]      = nullptr;
        delete mpMenuSelBackPane[i];  mpMenuSelBackPane[i]  = nullptr;
        delete mpMenuBarShadowPane[i];mpMenuBarShadowPane[i]= nullptr;
        delete mpMenuBarTextPane[i];  mpMenuBarTextPane[i]  = nullptr;
        delete mpArrowL[i];           mpArrowL[i]           = nullptr;
        delete mpArrowR[i];           mpArrowR[i]           = nullptr;
        delete mpMenuSlider[i];       mpMenuSlider[i]       = nullptr;
    }

    for (int i = 0; i < 2; i++) {
        delete mpYesNoBase[i];    mpYesNoBase[i]    = nullptr;
        delete mpYesNoText[i];    mpYesNoText[i]    = nullptr;
        delete mpYesNoCurWaku[i]; mpYesNoCurWaku[i] = nullptr;
    }

    delete mpYesNoMoveAnm;          mpYesNoMoveAnm         = nullptr;
    delete mpYesNoSelBaseAnm;       mpYesNoSelBaseAnm       = nullptr;
    delete mpYesNoUnselBaseAnm;     mpYesNoUnselBaseAnm     = nullptr;
    delete mpYesNoCurWakuColorAnm;  mpYesNoCurWakuColorAnm  = nullptr;
    delete mpYesNoCurWakuTexAnm;    mpYesNoCurWakuTexAnm    = nullptr;

    mpButtonsParent = NULL;

    delete mpIconScreen;
    mpIconScreen = NULL;

    for (int i = 0; i < 2; i++) {
        if (mpButtonAB[i] != NULL) {
            delete mpButtonAB[i];
            mpButtonAB[i] = NULL;
        }
        if (mpButtonText[i] != NULL) {
            delete mpButtonText[i];
            mpButtonText[i] = NULL;
        }
    }

    for (int i = 0; i < 5; i++) {
        delete mpParent[i];
        mpParent[i] = nullptr;
    }

    if (mpMount) {
        JKRUnmountArchive(mpMount->getArchive());
        mpMount->destroy();
        mpMount = nullptr;
    }

    if (mpArchive) {
        JKRUnmountArchive(mpArchive);
        mpArchive = nullptr;
    }

    dComIfGp_setOptionResArchive(nullptr);
}

void dMenuCust_Settings_c::_close() {
    mClosed = true;
    Config::WriteConfig();
    for (int i = 0; i < 4; i++) {
        if (mpParent[i] == nullptr)
            continue;
        mpParent[i]->scale(0.0f, 0.0f);
        mpParent[i]->setAlphaRate(0.0f);
    }
    if (mpDrawCursor) {
        mpDrawCursor->setAlphaRate(0.0f);
    }
    dComIfGp_setOptionResArchive(nullptr);

    if (mpStick) {
        mpStick->setWaitParm(5, 2, 1, 1, 0.9f, 0.5f, 0, 0x800);
        mpStick->setFirstWaitTime(8);
        mpStick->init();
    }
}

bool dMenuCust_Settings_c::setupSlider() {
    static constexpr u64 TAG_SLIDER_HIDE_N_LET[MENU_VISIBLE_SLOTS] = {
        J2D_TAG("N_let_00"), J2D_TAG("N_let_01"), J2D_TAG("N_let_02"),
        J2D_TAG("N_let_03"), J2D_TAG("N_let_04"), J2D_TAG("N_let_05"),
    };
    static constexpr u64 TAG_SLIDER_FLAME[MENU_VISIBLE_SLOTS] = {
        J2D_TAG("flame_00"), J2D_TAG("flame_01"), J2D_TAG("flame_02"),
        J2D_TAG("flame_03"), J2D_TAG("flame_04"), J2D_TAG("flame_05"),
    };
    static constexpr u64 TAG_SLIDER_SHA[MENU_VISIBLE_SLOTS] = {
        J2D_TAG("sha_00_n"), J2D_TAG("sha_01_n"), J2D_TAG("sha_02_n"),
        J2D_TAG("sha_03_n"), J2D_TAG("sha_04_n"), J2D_TAG("sha_05_n"),
    };
    static constexpr u64 TAG_SLIDER_MENU[MENU_VISIBLE_SLOTS] = {
        J2D_TAG("menu_0_n"), J2D_TAG("menu_1_n"), J2D_TAG("menu_2_n"),
        J2D_TAG("menu_3_n"), J2D_TAG("menu_4_n"), J2D_TAG("menu_5_n"),
    };
    static constexpr u64 TAG_SLIDER_MENU_N[MENU_VISIBLE_SLOTS] = {
        J2D_TAG("menu_n0"), J2D_TAG("menu_n1"), J2D_TAG("menu_n2"),
        J2D_TAG("menu_n3"), J2D_TAG("menu_n4"), J2D_TAG("menu_n5"),
    };
    static constexpr u64 TAG_SET_L[MENU_VISIBLE_SLOTS] = {
        J2D_TAG("y_set_l0"), J2D_TAG("y_set_l1"), J2D_TAG("y_set_l2"),
        J2D_TAG("y_set_l3"), J2D_TAG("y_set_l4"), J2D_TAG("y_set_l5"),
    };
    static constexpr u64 TAG_SET_R[MENU_VISIBLE_SLOTS] = {
        J2D_TAG("y_set_r0"), J2D_TAG("y_set_r1"), J2D_TAG("y_set_r2"),
        J2D_TAG("y_set_r3"), J2D_TAG("y_set_r4"), J2D_TAG("y_set_r5"),
    };
    static constexpr u64 TAG_CIRCLE[MENU_VISIBLE_SLOTS] = {
        J2D_TAG("y_set_p0"), J2D_TAG("y_set_p1"), J2D_TAG("y_set_p2"),
        J2D_TAG("y_set_p3"), J2D_TAG("y_set_p4"), J2D_TAG("y_set_p5"),
    };

    mpSliderScreen = new J2DScreen();
    if (!setScreenPriorityWithFallback(mpSliderScreen, "zelda_cust_option_select_menu.blo",
                                       "zelda_option_select_menu.blo", 0x20000, mpArchive)) {
        delete mpSliderScreen;
        mpSliderScreen = nullptr;
        return false;
    }
    hidePaneIfFound(mpSliderScreen, J2D_TAG("base_a_n"));
    hidePaneIfFound(mpSliderScreen, J2D_TAG("l_arrow"));
    hidePaneIfFound(mpSliderScreen, J2D_TAG("r_arrow"));

    for (int i = 0; i < MENU_VISIBLE_SLOTS; i++) {
        hidePaneIfFound(mpSliderScreen, TAG_SLIDER_HIDE_N_LET[i]);
        hidePaneIfFound(mpSliderScreen, TAG_SLIDER_FLAME[i]);
        hidePaneIfFound(mpSliderScreen, TAG_SLIDER_SHA[i]);
        hidePaneIfFound(mpSliderScreen, TAG_SLIDER_MENU[i]);
        hidePaneIfFound(mpSliderScreen, TAG_SLIDER_MENU_N[i]);
        hidePaneIfFound(mpSliderScreen, TAG_SET_L[i]);

        mpMenuSlider[i] = new dMenu_Slider();
        mpMenuSlider[i]->mpCircle = new CPaneMgr(mpSliderScreen, TAG_CIRCLE[i], 0, nullptr);
        hidePaneIfFound(mpScreen, TAG_CIRCLE[i]);
    }
    return true;
}

void dMenuCust_Settings_c::_create() {
    mpBackScreen = new J2DScreen();
    mpBackScreen->setPriority("zelda_option_base.blo", 0x20000, mpArchive);

    mpScreen = new J2DScreen();
    if (!setScreenPriorityWithFallback(mpScreen, "zelda_cust_option_select_menu.blo",
                                       "zelda_option_select_menu.blo", 0x20000, mpArchive)) {
        _delete();
        return;
    }
    hidePaneIfFound(mpScreen, J2D_TAG("base_a_n"));
    hidePaneIfFound(mpScreen, J2D_TAG("l_arrow"));
    hidePaneIfFound(mpScreen, J2D_TAG("r_arrow"));

    for (int i = 0; i < MENU_VISIBLE_SLOTS; i++) {
        mpArrowL[i] = new CPaneMgr(mpScreen, TAG_ARROW_L[i], 0, nullptr);
        mpArrowR[i] = new CPaneMgr(mpScreen, TAG_ARROW_R[i], 0, nullptr);
    }

    mpTextScreen = new J2DScreen();
    if (!setScreenPriorityWithFallback(mpTextScreen, "zelda_cust_option_menu_text.blo",
                                       "zelda_option_menu_text.blo", 0x20000, mpArchive)) {
        _delete();
        return;
    }
    mpTextScreen->setScissor(true);
    dPaneClass_showNullPane(mpTextScreen);

    mpShadowScreen = new J2DScreen();
    if (!setScreenPriorityWithFallback(mpShadowScreen, "zelda_cust_option_menu_shadow.blo",
                                       "zelda_option_menu_shadow.blo", 0x20000, mpArchive)) {
        _delete();
        return;
    }
    dPaneClass_showNullPane(mpShadowScreen);

    mpSelectScreen = new J2DScreen();
    mpSelectScreen->setPriority("zelda_file_select_yes_no_window.blo", 0x1100000, mpArchive);
    dPaneClass_showNullPane(mpSelectScreen);

    ResTIMG* timg = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG', "tt_block8x8.bti");
    mpBlackTex = new J2DPicture(timg);
    mpBlackTex->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(0, 0, 0, 0xff));
    mpBlackTex->setAlpha(0);

    JUTFont* font    = mDoExt_getMesgFont();
    JUTFont* rubyfont = mDoExt_getRubyFont();

    for (int i = 0; i < MENU_VISIBLE_SLOTS; i++) {
        mpMenuBarPane[i]      = new CPaneMgr(mpScreen,       TAG_LET_N[i],  0, nullptr);
        mpMenuSelBackPane[i]  = new CPaneMgr(mpScreen,       TAG_MENU_N[i], 0, nullptr);
        mpMenuBarShadowPane[i]= new CPaneMgr(mpShadowScreen, TAG_LET_N[i],  0, nullptr);
        mpMenuBarTextPane[i]  = new CPaneMgr(mpTextScreen,   TAG_LET_N[i],  0, nullptr);
        mpMenuBarFrame[i]     = (J2DPicture*)mpScreen->search(TAG_FLAME[i]);

        mpLabelTb[i][0] = (J2DTextBox*)mpScreen->search(TAG_LABEL_SHADOW[i]);
        mpLabelTb[i][1] = (J2DTextBox*)mpScreen->search(TAG_LABEL[i]);
        for (int j = 0; j < 2; j++) {
            mpLabelTb[i][j]->setFont(font);
            mpLabelTb[i][j]->setString(0x40, "");
        }

        mpValueTb[i][0] = (J2DTextBox*)mpTextScreen->search(TAG_VALUE_SHADOW[i]);
        mpValueTb[i][1] = (J2DTextBox*)mpTextScreen->search(TAG_VALUE[i]);
        for (int j = 0; j < 2; j++) {
            mpValueTb[i][j]->setFont(font);
            mpValueTb[i][j]->setString(0x40, "");
            mValueBaseX[i][j] = mpValueTb[i][j]->getTranslateX();
        }
        for (int j = 0; j < 4; j++) {
            mpValueNeighborTb[i][j] = (J2DTextBox*)mpTextScreen->search(TAG_VALUE_NEIGHBORS[i][j]);
            if (mpValueNeighborTb[i][j] == nullptr)
                continue;
            mpValueNeighborTb[i][j]->setFont(font);
            mpValueNeighborTb[i][j]->setString(0x40, "");
            mpValueNeighborTb[i][j]->hide();
            mValueNeighborBaseX[i][j] = mpValueNeighborTb[i][j]->getTranslateX();
        }
    }

    mSelBlack   = mpMenuBarFrame[1]->getBlack();
    mSelWhite   = mpMenuBarFrame[1]->getWhite();
    mUnselBlack = mpMenuBarFrame[0]->getBlack();
    mUnselWhite = mpMenuBarFrame[0]->getWhite();

    for (int j = 0; j < 2; j++) {
        mLabelSelBlack[j]   = mpLabelTb[1][j]->getBlack();
        mLabelSelWhite[j]   = mpLabelTb[1][j]->getWhite();
        mLabelUnselBlack[j] = mpLabelTb[0][j]->getBlack();
        mLabelUnselWhite[j] = mpLabelTb[0][j]->getWhite();
    }

    mSelBlack.a   = 0xff;
    mUnselBlack.a = 0xff;

    mpHeaderTb[0] = (J2DTextBox*)mpBackScreen->search(TAG_HEADER_SHADOW);
    mpHeaderTb[1] = (J2DTextBox*)mpBackScreen->search(TAG_HEADER_MAIN);
    for (int i = 0; i < 2; i++) {
        mpHeaderTb[i]->setFont(rubyfont);
        mpHeaderTb[i]->setFontSize(
            18.0f * mDoGph_gInf_c::getScale(),
            18.0f * mDoGph_gInf_c::getScale());
        mpHeaderTb[i]->setString(0x40, "Settings");
    }
    hidePaneIfFound(mpBackScreen, J2D_TAG("t_t00"));
    hidePaneIfFound(mpBackScreen, J2D_TAG("t_t01"));

    mpDrawCursor = new dSelect_cursor_c(2, 1.0f, nullptr);
    mpDrawCursor->setAlphaRate(0.0f);
    mpDrawCursor->setScale(0.0f);
    mpDrawCursor->setParam(1.01f, 0.85f, 0.02f, 0.5f, 0.5f);
    mpDrawCursor->offPlayAnime(0);

    mpMeterArrows = new dMeterHaihai_c(3);

    void* bck = JKRGetNameResource("zelda_file_select_yes_no_window.bck", mpArchive);
    mpYesNoMoveAnm      = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    mpYesNoSelBaseAnm   = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    mpYesNoUnselBaseAnm = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    mpYesNoMoveAnm->searchUpdateMaterialID(mpSelectScreen);
    mpYesNoSelBaseAnm->searchUpdateMaterialID(mpSelectScreen);
    mpYesNoUnselBaseAnm->searchUpdateMaterialID(mpSelectScreen);

    void* bpk = JKRGetNameResource("zelda_file_select_yes_no_window.bpk", mpArchive);
    mpYesNoCurWakuColorAnm = (J2DAnmColor*)J2DAnmLoaderDataBase::load(bpk);
    mpYesNoCurWakuColorAnm->searchUpdateMaterialID(mpSelectScreen);

    void* btk = JKRGetNameResource("zelda_file_select_yes_no_window.btk", mpArchive);
    mpYesNoCurWakuTexAnm = (J2DAnmTextureSRTKey*)J2DAnmLoaderDataBase::load(btk);
    mpYesNoCurWakuTexAnm->searchUpdateMaterialID(mpSelectScreen);

    for (int i = 0; i < 2; i++) {
        mpYesNoBase[i]    = new CPaneMgr(mpSelectScreen, TAG_YES_BASE[i], 0, nullptr);
        mpYesNoText[i]    = new CPaneMgr(mpSelectScreen, TAG_YES_TEXT[i], 0, nullptr);
        mpYesNoCurWaku[i] = new CPaneMgr(mpSelectScreen, TAG_YES_WAKU[i], 0, nullptr);

        J2DTextBox* tb = (J2DTextBox*)mpYesNoText[i]->getPanePtr();
        tb->setFont(font);
        tb->setString(0x20, i == (int)ConfirmSel::Yes ? "Yes" : "No");
    }

    mpWarning = new dFile_warning_c(mpArchive, 1);
    mpWarning->setFontColor(
        JUtility::TColor(0, 0, 0, 0),
        JUtility::TColor(0xc8, 0xc8, 0xc8, 0xff));

    mpSelectScreen->scale(mDoGph_gInf_c::getScale(), 1.0f);
    mpSelectScreen->translate(mDoGph_gInf_c::getMinXF(), 0.0f);
    for (int i = 0; i < 2; i++) {
        J2DPane* yesNoText = mpSelectScreen->search(TAG_YES_TEXT[i]);
        yesNoText->setBasePosition(J2DBasePosition_4);
        yesNoText->scale(mDoGph_gInf_c::getInvScale(), 1.0f);
    }

    setupSlider();

    mpParent[0] = new CPaneMgr(mpScreen,       J2D_TAG("n_all"), 2, nullptr);
    mpParent[1] = new CPaneMgr(mpBackScreen,   J2D_TAG("n_all"), 2, nullptr);
    mpParent[2] = new CPaneMgr(mpTextScreen,   J2D_TAG("n_all"), 2, nullptr);
    mpParent[3] = new CPaneMgr(mpShadowScreen, J2D_TAG("nall"),  2, nullptr);
    if (mpSliderScreen != nullptr) {
        mpParent[4] = new CPaneMgr(mpSliderScreen, J2D_TAG("n_all"), 2, nullptr);
    }

    for (int i = 0; i < 5; i++) {
        if (mpParent[i] == nullptr) {
            continue;
        }
        mpParent[i]->scale(1.0f, 1.0f);
        mpParent[i]->setAlphaRate(1.0f);
        mParentBase[i] = {mpParent[i]->getTranslateX(), mpParent[i]->getTranslateY()};
    }

    initSliderGeometry();
    screenSet();
    screenSetDoIcon();
}

void dMenuCust_Settings_c::initSliderGeometry() {
    for (int i = 0; i < MENU_VISIBLE_SLOTS; i++) {
        mArrowPosL[i] = mpArrowL[i]->getGlobalVtxCenter(mpArrowL[i]->mPane, false, 0);
        mArrowPosR[i] = mpArrowR[i]->getGlobalVtxCenter(mpArrowR[i]->mPane, false, 0);

        mpArrowL[i]->hide();
        mpArrowR[i]->hide();

        f32 initTransX = mpMenuSlider[i]->mpCircle->getTranslateX();
        mpMenuSlider[i]->mpCircle->translate(-initTransX, mpMenuSlider[i]->mpCircle->getTranslateY());
        mpMenuSlider[i]->mpCircle->translate(
            mpMenuSlider[i]->mpCircle->getTranslateX() + initTransX / 3.0f,
            mpMenuSlider[i]->mpCircle->getTranslateY() + 1.0f);
        mpMenuSlider[i]->mpCircle->hide();
        mpMenuSlider[i]->mInitPosX = mpMenuSlider[i]->mpCircle->getPosX();

        Vec circleCenter = mpMenuSlider[i]->mpCircle->getGlobalVtxCenter(
            mpMenuSlider[i]->mpCircle->mPane, false, 0);

        mpMenuSlider[i]->mSliderArrowPosL   = circleCenter;
        mpMenuSlider[i]->mSliderArrowPosL.x = mpMenuSlider[i]->mpCircle->getInitPosX() + initTransX / 1.5f;
        mpMenuSlider[i]->mSliderArrowPosR   = circleCenter;
        mpMenuSlider[i]->mSliderArrowPosR.x = mpMenuSlider[i]->mpCircle->getInitPosX() + initTransX * 2.0f;

        mpMenuSlider[i]->mLineX     = mArrowPosL[i].x + initTransX / 3.0f;
        mpMenuSlider[i]->mLineY     = circleCenter.y - 1.0f;
        mpMenuSlider[i]->mLineWidth = mpMenuSlider[i]->mSliderArrowPosR.x
                                    - mpMenuSlider[i]->mSliderArrowPosL.x - 15.0f;

        mpMenuSlider[i]->mSliderArrowPosL.x -= 15.0f;
        mpMenuSlider[i]->mSliderArrowPosR.x += 15.0f;
    }
}

void dMenuCust_Settings_c::screenSet() {
    updateAllSlotText();
    updateCursorPos();
}

void dMenuCust_Settings_c::navPush(int idx) {
    const MenuItem& item = (*activeFrame().categoryList)[idx];

    std::visit([&](const auto& v) {
        using T = std::decay_t<decltype(v)>;
        if constexpr (std::is_same_v<T, MenuCategory>) {
            mNavStack.emplace_back(NavFrame{
                .categoryList = &v.contents,
                .categoryIdx  = -1,
                .cursorSlot   = 0,
                .scrollOffset = 0,
                .headerLabel  = v.label
            });
            for (int i = 0; i < 2; i++)
                mpHeaderTb[i]->setString(0x40, v.label);
            startListTransition(1);
        } else {
            applyOptionChange(v, 1);
            commitOption(v, 0);
            seConfirm();
        }
    }, item);

    updateAllSlotText();
    updateCursorPos();
}

void dMenuCust_Settings_c::navPop() {
    if (mNavStack.size() <= 1)
        return;

    mNavStack.pop_back();
    const char* label = activeFrame().headerLabel;
    for (int i = 0; i < 2; i++)
        mpHeaderTb[i]->setString(0x40, label);
    startListTransition(-1);

    updateAllSlotText();
    updateCursorPos();
}

const std::vector<MenuItem>& dMenuCust_Settings_c::activeOptionList() const {
    return *activeFrame().categoryList;
}

int dMenuCust_Settings_c::activeCategoryOptionIdx() const {
    const NavFrame& f = activeFrame();
    return f.scrollOffset + f.cursorSlot;
}

const MenuOption& dMenuCust_Settings_c::activeOption() const {
    return std::get<MenuOption>(activeOptionList()[activeCategoryOptionIdx()]);
}

int dMenuCust_Settings_c::visibleListCount() const {
    if (atCategoryList())
        return static_cast<int>(activeFrame().categoryList->size());
    return static_cast<int>(activeOptionList().size());
}

void dMenuCust_Settings_c::cursorDown() {
    NavFrame& f     = activeFrame();
    const int total = visibleListCount();

    if (total <= 0) return;

    int absIdx = f.scrollOffset + f.cursorSlot + 1;
    if (absIdx >= total)
        absIdx = 0;

    if (absIdx == 0) {
        f.scrollOffset = 0;
        f.cursorSlot   = 0;
    } else if (f.cursorSlot < MENU_VISIBLE_SLOTS - 1) {
        f.cursorSlot++;
    } else {
        f.scrollOffset = std::min(f.scrollOffset + 1, total - MENU_VISIBLE_SLOTS);
    }

    updateAllSlotText();
    updateCursorPos();
}

void dMenuCust_Settings_c::cursorUp() {
    NavFrame& f     = activeFrame();
    const int total = visibleListCount();

    if (total <= 0) return;

    int absIdx = f.scrollOffset + f.cursorSlot - 1;
    if (absIdx < 0)
        absIdx = total - 1;

    if (absIdx == total - 1) {
        f.scrollOffset = std::max(0, total - MENU_VISIBLE_SLOTS);
        f.cursorSlot   = absIdx - f.scrollOffset;
    } else if (f.cursorSlot > 0) {
        f.cursorSlot--;
    } else {
        f.scrollOffset = std::max(0, f.scrollOffset - 1);
    }

    updateAllSlotText();
    updateCursorPos();
}

void dMenuCust_Settings_c::cursorJumpDown() {
    NavFrame& f     = activeFrame();
    const int total = visibleListCount();

    int absIdx = f.scrollOffset + f.cursorSlot + MENU_JUMP_SIZE;
    if (absIdx >= total)
        absIdx = 0;

    f.scrollOffset = std::max(0, std::min(absIdx, total - MENU_VISIBLE_SLOTS));
    f.cursorSlot   = absIdx - f.scrollOffset;

    updateAllSlotText();
    updateCursorPos();
}

void dMenuCust_Settings_c::cursorJumpUp() {
    NavFrame& f     = activeFrame();
    const int total = visibleListCount();

    int absIdx = f.scrollOffset + f.cursorSlot - MENU_JUMP_SIZE;
    if (absIdx < 0)
        absIdx = total - 1;

    f.scrollOffset = std::max(0, std::min(absIdx, total - MENU_VISIBLE_SLOTS));
    f.cursorSlot   = absIdx - f.scrollOffset;

    updateAllSlotText();
    updateCursorPos();
}

RebindState mRebind;

void dMenuCust_Settings_c::updateRebindText() {
    if (!mRebind.active) return;

    int sec = (int)(mRebind.timeoutFrames / 30.0f) + 1;
    if (sec < 1) sec = 1;

    char buf[48];
    snprintf(buf, sizeof(buf), "Press a button within %d seconds...", sec);
    mpWarning->field_0x20->setString(48, buf);
}

void dMenuCust_Settings_c::openRebindDialog(const MenuOption& opt) {
    mRebind.active        = true;
    mRebind.action        = opt.rebindAction;
    mRebind.slot          = opt.rebindSlot;
    mRebind.source        = opt.rebindSource;
    mRebind.timeoutFrames = REBIND_REVERT_FRAMES;
    mRebind.guardFrames   = REBIND_BLOCK_FRAMES;
    mStatus               = MenuStatus::Rebind;

    mpWarning->openInit();

    Z2GetAudioMgr()->seStart(Z2SE_SY_EXP_WIN_OPEN, nullptr, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
    updateRebindText();
}

void dMenuCust_Settings_c::closeRebindDialog(bool accepted) {
    mRebind  = {};
    mStatus  = MenuStatus::Active;

    mpYesNoBase[0]->show();
    mpYesNoBase[1]->show();

    mpWarning->closeInit();
    Z2GetAudioMgr()->seStart(Z2SE_SY_EXP_WIN_CLOSE, nullptr, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
    accepted ? seConfirm() : seBack();

    updateAllSlotText();
}

static void discardPendingBindingInput() {
    int key = 0;
    int device = -1;
    RF_InputBinding binding;
    rfInputPollLastPressedKey(&key);
    rfInputPollLastGamepadInput(&device, &binding);
}

void dMenuCust_Settings_c::processRebindInput() {
    mpWarning->_move();

    if (mRebind.guardFrames > 0.0f) {
        mRebind.guardFrames -= 1.0f;
        discardPendingBindingInput();
        return;
    }

    RF_InputBinding captured = RF_BindingNone();
    bool got = false;

    int key = 0;
    if (rfInputPollLastPressedKey(&key)) {
        if (key == SDL_SCANCODE_ESCAPE) {
            closeRebindDialog(false);
            return;
        }

        const bool keyboardAllowed = mRebind.source == RebindSource::Keyboard || mRebind.source == RebindSource::Any;
        if (keyboardAllowed && InputConfig::isListenCandidate(key)) {
            captured = { RF_SRC_KEYBOARD, key };
            got = true;
        }
    }

    if (!got && (mRebind.source == RebindSource::Gamepad || mRebind.source == RebindSource::Any)) {
        RF_InputBinding b;
        int device = -1;
        if (rfInputPollLastGamepadInput(&device, &b)) {
            captured = b;
            got = true;
        }
    }

    if (got) {
        Config::input.applyRebind(mRebind.action, mRebind.slot, captured);
        closeRebindDialog(true);
        return;
    }

    mRebind.timeoutFrames -= 1.0f;
    if (mRebind.timeoutFrames <= 0.0f)
        closeRebindDialog(false);
}

void dMenuCust_Settings_c::setNeighborText(int slot, int firstPane, const char* text) {
    for (int j = firstPane; j < firstPane + 2; j++) {
        if (mpValueNeighborTb[slot][j] != nullptr)
            mpValueNeighborTb[slot][j]->setString(0x40, text);
    }
}

void dMenuCust_Settings_c::startListTransition(int dir) {
    mListTransition = { LIST_SLIDE_FRAMES, dir };
    updateListTransition();
}

void dMenuCust_Settings_c::updateListTransition() {
    if (mListTransition.dir == 0)
        return;

    if (mListTransition.frames == 0) {
        mListTransition = {};
        updateCursorPos();
        return;
    }

    mListTransition.frames--;
    const f32 progress = 1.0f - static_cast<f32>(mListTransition.frames) / LIST_SLIDE_FRAMES;
    const f32 offset = mListTransition.dir * LIST_SLIDE_DISTANCE * (1.0f - progress);
    mListAlpha = progress;

    for (int i = 0; i < 5; i++) {
        if (i != BACKGROUND_PARENT && mpParent[i] != nullptr)
            mpParent[i]->translate(mParentBase[i][0] + offset, mParentBase[i][1]);
    }

    updateCursorPos();
}

void dMenuCust_Settings_c::startValueSlide(int dir, const std::string& previousLabel) {
    const int slot = activeFrame().cursorSlot;
    if (slot < 0 || slot >= MENU_VISIBLE_SLOTS)
        return;

    const char* current = activeOption().currentLabel();
    mValueSlide = { slot, VALUE_SLIDE_FRAMES, dir, current ? current : "" };

    for (int j = 0; j < 2; j++)
        mpValueTb[slot][j]->setString(0x40, previousLabel.c_str());

    const int incoming = dir > 0 ? 0 : 2;
    setNeighborText(slot, incoming, mValueSlide.label.c_str());

    for (int j = 0; j < 4; j++) {
        J2DTextBox* tb = mpValueNeighborTb[slot][j];
        if (tb == nullptr)
            continue;
        tb->setCharColor(mpValueTb[slot][1]->getCharColor());
        tb->setGradColor(mpValueTb[slot][1]->getGradColor());
        tb->show();
    }
}

void dMenuCust_Settings_c::finishValueSlide() {
    const int slot = mValueSlide.slot;
    if (slot < 0)
        return;

    for (int j = 0; j < 2; j++) {
        mpValueTb[slot][j]->setString(0x40, mValueSlide.label.c_str());
        mpValueTb[slot][j]->translate(mValueBaseX[slot][j], mpValueTb[slot][j]->getTranslateY());
    }
    for (int j = 0; j < 4; j++) {
        J2DTextBox* tb = mpValueNeighborTb[slot][j];
        if (tb == nullptr)
            continue;
        tb->translate(mValueNeighborBaseX[slot][j], tb->getTranslateY());
        tb->hide();
    }
    mValueSlide = {};
}

void dMenuCust_Settings_c::updateValueSlide() {
    const int slot = mValueSlide.slot;
    if (slot < 0)
        return;

    if (--mValueSlide.frames <= 0) {
        finishValueSlide();
        return;
    }

    const f32 distance = mValueSlide.dir > 0
        ? mValueNeighborBaseX[slot][NEIGHBOR_MINUS_SHADOW] - mValueBaseX[slot][0]
        : mValueNeighborBaseX[slot][NEIGHBOR_PLUS_SHADOW] - mValueBaseX[slot][0];
    const f32 offset = distance * (VALUE_SLIDE_FRAMES - mValueSlide.frames) / VALUE_SLIDE_FRAMES;

    for (int j = 0; j < 2; j++)
        mpValueTb[slot][j]->translate(mValueBaseX[slot][j] + offset, mpValueTb[slot][j]->getTranslateY());
    for (int j = 0; j < 4; j++) {
        J2DTextBox* tb = mpValueNeighborTb[slot][j];
        if (tb != nullptr)
            tb->translate(mValueNeighborBaseX[slot][j] + offset, tb->getTranslateY());
    }
}

void dMenuCust_Settings_c::_move() {
    if (mStatus == MenuStatus::Opening || mStatus == MenuStatus::Done)
        return;

    if (mSettingsChanged) {
        mSettingsChanged = false;
        updateAllSlotText();
    }

    updateValueSlide();
    updateListTransition();

    if (mStatus == MenuStatus::Confirm) {
        processConfirmInput();
        updateConfirmText();
        tickConfirmCountdown();
        return;
    }
    if (mStatus == MenuStatus::Rebind) {
        processRebindInput();
        updateRebindText();
        return;
    }

    processInput();
}

void dMenuCust_Settings_c::processInput() {
    if (atCategoryList())
        processCategoryListInput();
    else
        processOptionListInput();
}

void dMenuCust_Settings_c::processCategoryListInput() {
    if (navDown()) {
        seCursor();
        cursorDown();
    } else if (navUp()) {
        seCursor();
        cursorUp();
    } else if (mDoCPd_c::getTrigR(PAD_1)) {
        seCursor();
        cursorJumpDown();
    } else if (mDoCPd_c::getTrigL(PAD_1)) {
        seCursor();
        cursorJumpUp();
    } else if (dMw_A_TRIGGER()) {
        seConfirm();
        navPush(activeFrame().cursorSlot + activeFrame().scrollOffset);
    } else if (mDoCPd_c::getTrigB(PAD_1)) {
        seBack();
        if (mNavStack.size() > 1)
            navPop();
        else
            mStatus = MenuStatus::Done;
    }
}

void dMenuCust_Settings_c::processOptionListInput() {
    if (mDoCPd_c::getTrigB(PAD_1)) {
        seBack();
        resetSliderHold();
        navPop();
        return;
    }
    
    if (visibleListCount() == 0) return;
    const bool downTrig  = navDown();
    const bool upTrig    = navUp();
    const bool leftTrig  = navLeft();
    const bool rightTrig = navRight();

    if (downTrig) {
        seCursor();
        resetSliderHold();
        cursorDown();
        return;
    }
    if (upTrig) {
        seCursor();
        resetSliderHold();
        cursorUp();
        return;
    }

    if (mDoCPd_c::getTrigR(PAD_1)) {
        seCursor();
        resetSliderHold();
        cursorJumpDown();
        return;
    }
    if (mDoCPd_c::getTrigL(PAD_1)) {
        seCursor();
        resetSliderHold();
        cursorJumpUp();
        return;
    }

    if (leftTrig || rightTrig) {
        const int dir = rightTrig ? 1 : -1;
        const MenuOption& opt = activeOption();

        if (opt.type == OptionType::Slider) {
            updateSliderHold(dir);
        } else {
            resetSliderHold();
            int oldInt  = opt.valuePtr ? *opt.valuePtr : 0;
            bool oldBool = opt.boolPtr ? *opt.boolPtr : false;

            if (opt.confirmOnChange)
                openConfirmDialog(activeCategoryOptionIdx(), oldInt, oldBool);

            const char* previous = opt.currentLabel();
            const std::string previousLabel = previous ? previous : "";

            int newVal = applyOptionChange(opt, dir);
            if (newVal >= 0)
                commitOption(opt, newVal);

            seChange();
            updateAllSlotText();
            if (opt.type == OptionType::Toggle || opt.type == OptionType::Cycle)
                startValueSlide(dir, previousLabel);
        }
        return;
    }

    if (mSliderInput.dir != 0) {
        const MenuOption& opt = activeOption();
        if (opt.type == OptionType::Slider) {
            mSliderInput.holdTimer += 1.0f;
            bool shouldTick = false;
            if (mSliderInput.holdTimer >= INPUT_HOLD_DELAY) {
                shouldTick = true;
                mSliderInput.holdTimer -= INPUT_HOLD_REPEAT;
            }

            if (shouldTick) {
                float newVal = opt.sliderAdvance(mSliderInput.dir);
                commitOption(opt, newVal);
                seChange();
                updateAllSlotText();
            }
        } else {
            resetSliderHold();
        }
    }

    if (!mDoCPd_c::getHoldLeft(PAD_1) && !mDoCPd_c::getHoldRight(PAD_1))
        resetSliderHold();

    if (mDoCPd_c::getTrigA(PAD_1)) {
        const MenuOption& opt = activeOption();
        if (opt.type == OptionType::Action) {
            seConfirm();
            commitOption(opt, 0);
        } else if (opt.type == OptionType::Rebind) {
            seConfirm();
            openRebindDialog(opt);
        }
        return;
    }
}

int dMenuCust_Settings_c::applyOptionChange(const MenuOption& opt, int dir) {
    int result = -1;
    switch (opt.type) {
        case OptionType::Cycle:
            if (opt.valuePtr || opt.fvaluePtr)
                result = static_cast<int>(opt.cycleAdvance(dir));
            break;

        case OptionType::Toggle:
            if (opt.boolPtr) {
                *opt.boolPtr = !(*opt.boolPtr);
                result = *opt.boolPtr ? 1 : 0;
            } else if (opt.valuePtr) {
                *opt.valuePtr = (*opt.valuePtr) ? 0 : 1;
                result = *opt.valuePtr;
            }
            break;
        case OptionType::Slider:
            if (opt.fvaluePtr || opt.valuePtr) {
                const float newVal = opt.sliderAdvance(dir);
                result = 0;
                commitOption(opt, newVal);
            }
            break;
        case OptionType::Action:
            break;
    }

    if (result < 0) return result;

    return result;
}

void dMenuCust_Settings_c::updateSliderHold(int dir) {
    if (!mSliderParamsApplied) {
        modifyInputAcceleration(10, 1, .1);
        mSliderParamsApplied = true;
    }
    if (visibleListCount() == 0) return;
    if (mSliderInput.dir != dir) {
        mSliderInput.dir       = dir;
        mSliderInput.holdTimer = 0;

        const MenuOption& opt = activeOption();
        float newVal = opt.sliderAdvance(dir);
        commitOption(opt, newVal);
        seChange();
        updateAllSlotText();
    }
}

void dMenuCust_Settings_c::resetSliderHold() {
    if (mSliderParamsApplied) {
        modifyInputAcceleration(STICK_NAV_ACCEL_STEP, STICK_NAV_ACCEL_PREWAIT, STICK_NAV_REPEAT_DELAY_X);
        mSliderParamsApplied = false;
    }
    mSliderInput = {};
}

void dMenuCust_Settings_c::openConfirmDialog(int optionIdx, int oldIntVal, bool oldBoolVal) {
    mConfirm.revertFrames = CONFIRM_REVERT_FRAMES;
    mConfirm.open         = true;
    mConfirm.selection    = ConfirmSel::Yes;
    mConfirm.optionIdx    = optionIdx;
    mConfirm.snapshotInt  = oldIntVal;
    mConfirm.snapshotBool = oldBoolVal;
    mStatus               = MenuStatus::Confirm;

    mpWarning->openInit();

    ((J2DTextBox*)mpYesNoText[(int)ConfirmSel::Yes]->getPanePtr())->setWhite(JUtility::TColor(0xff, 0xff, 0xff, 0xff));
    ((J2DTextBox*)mpYesNoText[(int)ConfirmSel::No]->getPanePtr())->setWhite(JUtility::TColor(0x96, 0x96, 0x96, 0xff));

    mpYesNoBase[(int)ConfirmSel::No]->getPanePtr()->setAnimation(mpYesNoMoveAnm);
    mpYesNoBase[(int)ConfirmSel::Yes]->getPanePtr()->setAnimation(mpYesNoMoveAnm);
    mYesNoMoveAnmFrame  = 0x473;
    mYesNoMoveAnmTarget = 0x47D;
    mpYesNoMoveAnm->setFrame(mYesNoMoveAnmFrame);
    mpYesNoBase[(int)ConfirmSel::No]->getPanePtr()->animationTransform();
    mpYesNoBase[(int)ConfirmSel::Yes]->getPanePtr()->animationTransform();
    Z2GetAudioMgr()->seStart(Z2SE_SY_EXP_WIN_OPEN, nullptr, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
}

void dMenuCust_Settings_c::tickConfirmCountdown() {
    mConfirm.revertFrames -= 1.0f;
    if (mConfirm.revertFrames <= 0.0f)
        revertConfirmChange();
}

void dMenuCust_Settings_c::processConfirmInput() {
    if (navLeft() || navRight() ||
        navUp()   || navDown()) {
        seCursor();
        mConfirm.selection = (mConfirm.selection == ConfirmSel::Yes)
                           ? ConfirmSel::No
                           : ConfirmSel::Yes;
    }

    if (dMw_A_TRIGGER()) {
        if (mConfirm.selection == ConfirmSel::Yes)
            acceptConfirmChange();
        else
            revertConfirmChange();
        return;
    }

    if (mDoCPd_c::getTrigB(PAD_1)) {
        revertConfirmChange();
        return;
    }

    mpWarning->_move();
}

void dMenuCust_Settings_c::revertConfirmChange() {
    const MenuOption& opt = std::get<MenuOption>(activeOptionList()[mConfirm.optionIdx]);

    if (opt.valuePtr)
        *opt.valuePtr = mConfirm.snapshotInt;
    if (opt.boolPtr)
        *opt.boolPtr  = mConfirm.snapshotBool;

    commitOption(opt, mConfirm.snapshotInt);

    mConfirm = {};
    mStatus  = MenuStatus::Active;

    mpWarning->closeInit();
    Z2GetAudioMgr()->seStart(Z2SE_SY_EXP_WIN_CLOSE, nullptr, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
    seBack();
    updateAllSlotText();
}

void dMenuCust_Settings_c::acceptConfirmChange() {
    Config::WriteConfig();

    mConfirm = {};
    mStatus  = MenuStatus::Active;

    mpWarning->closeInit();
    Z2GetAudioMgr()->seStart(Z2SE_SY_EXP_WIN_CLOSE, nullptr, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
    seConfirm();
    updateAllSlotText();
}

void dMenuCust_Settings_c::_draw() {
    if (!mpArchive)
        return;

    J2DGrafContext* ctx = dComIfGp_getCurrentGrafPort();

    scaleForAspect();
    cr::render::ortho::correctScale(mpButtonsParent);

    applyFade();

    cr::render::ortho::fullWidthOrtho(ctx);
    mpBlackTex->setAlpha(0xFF);
    mpBlackTex->draw(mDoGph_gInf_c::getMinXF() - 2000.0f, mDoGph_gInf_c::getMinYF() - 2000.0f,
                     mDoGph_gInf_c::getWidthF() + 4000.0f, mDoGph_gInf_c::getHeightF() + 4000.0f,
                     false, false, false);
    cr::render::ortho::resetOrtho(ctx);
    mpBackScreen->draw(0.0f, 0.0f, ctx);

    for (int i = 0; i < MENU_VISIBLE_SLOTS; i++)
        mpMenuBarPane[i]->scale(mRowScale[i], mRowScale[i]);

    mpScreen->draw(0.0f, 0.0f, ctx);

    const f32 sliderShift = mDoGph_gInf_c::isWide() ? 30.0f : 0.0f; // offset for the dot on the line
    for (int i = 0; i < MENU_VISIBLE_SLOTS; i++) {
        if (mpMenuSlider[i] != nullptr) {
            dMenu_Slider* sl = mpMenuSlider[i];
            const f32 delta = sliderShift - sl->mShiftApplied;
            if (delta != 0.0f) {
                sl->mpCircle->translate(sl->mpCircle->getTranslateX() + delta, sl->mpCircle->getTranslateY());
                sl->mInitPosX += delta;
                sl->mLineX += delta;
                sl->mShiftApplied = sliderShift;
            }
            mpMenuSlider[i]->draw(mFade * mListAlpha);
        }
    }
    if (mpSliderScreen != nullptr) {
        mpSliderScreen->draw(0.0f, 0.0f, ctx);
    }

    mpTextScreen->draw(0.0f, 0.0f, ctx);

    mpShadowScreen->draw(0.0f, 0.0f, ctx);

    if (mStatus == MenuStatus::Confirm || mStatus == MenuStatus::Rebind) {
        mpWarning->drawSelf();
        if (mStatus == MenuStatus::Confirm) mpSelectScreen->draw(0.0f, 0.0f, ctx);
    }

    if (mpDrawCursor) {
        mpDrawCursor->draw();
    }

    drawArrows();

    if (mStatus == MenuStatus::Confirm) {
        if (mYesNoMoveAnmFrame != mYesNoMoveAnmTarget) {
            mYesNoMoveAnmFrame += (mYesNoMoveAnmFrame < mYesNoMoveAnmTarget) ? 2 : -2;
            if ((mYesNoMoveAnmFrame > mYesNoMoveAnmTarget && mYesNoMoveAnmFrame < mYesNoMoveAnmTarget + 2) ||
                (mYesNoMoveAnmFrame < mYesNoMoveAnmTarget && mYesNoMoveAnmFrame > mYesNoMoveAnmTarget - 2))
                mYesNoMoveAnmFrame = mYesNoMoveAnmTarget;
            mpYesNoMoveAnm->setFrame(mYesNoMoveAnmFrame);
            mpYesNoBase[(int)ConfirmSel::No]->getPanePtr()->animationTransform();
            mpYesNoBase[(int)ConfirmSel::Yes]->getPanePtr()->animationTransform();
        }

        mYesNoColorAnmFrame = (mYesNoColorAnmFrame + 2) % mpYesNoCurWakuColorAnm->getFrameMax();
        mpYesNoCurWakuColorAnm->setFrame(mYesNoColorAnmFrame);

        mYesNoTexAnmFrame = (mYesNoTexAnmFrame + 2) % mpYesNoCurWakuTexAnm->getFrameMax();
        mpYesNoCurWakuTexAnm->setFrame(mYesNoTexAnmFrame);
    }
    mpIconScreen->draw(0.0f, 0.0f, ctx);
}

void dMenuCust_Settings_c::setFade(f32 fade) {
    mFade = fade;
}

void dMenuCust_Settings_c::applyFade() {
    if (mClosed)
        return;

    const f32 alpha = mFade * mListAlpha;
    for (int i = 0; i < 5; i++) {
        if (mpParent[i] != nullptr)
            mpParent[i]->setAlphaRate(i == BACKGROUND_PARENT ? mFade : alpha);
    }

    if (mpDrawCursor)
        mpDrawCursor->setAlphaRate(alpha);
}

void dMenuCust_Settings_c::setDraw() {
    dComIfGd_set2DOpa(this);
    if (mpDrawCursor)
        dComIfGd_set2DOpa(mpDrawCursor);
}

static void counterScaleLeaves(J2DPane* pane, f32 inv) {
    if (pane == nullptr) {
        return;
    }
    J2DPane* child = pane->getFirstChildPane();
    if (child == nullptr) {
        pane->setBasePosition(J2DBasePosition_4);
        pane->scale(inv, 1.0f);
        return;
    }
    for (; child != nullptr; child = child->getNextChildPane()) {
        counterScaleLeaves(child, inv);
    }
}

void dMenuCust_Settings_c::scaleForAspect() {
    mpBackScreen->scale(1.0f, 1.0f);
    mpBackScreen->translate(0.0f, 0.0f);

    const f32 rowInv = Config::display.scale_menus ? mDoGph_gInf_c::getInvScale() : 1.0f;
    constexpr int lastSlot = MENU_VISIBLE_SLOTS - 1;
    for (int j = 0; j < 2; j++) {
        mpValueTb[lastSlot][j]->setBasePosition(J2DBasePosition_4);
        mpValueTb[lastSlot][j]->scale(rowInv, 1.0f);
    }
    for (int j = 0; j < 4; j++) {
        if (mpValueNeighborTb[lastSlot][j] != nullptr) {
            mpValueNeighborTb[lastSlot][j]->setBasePosition(J2DBasePosition_4);
            mpValueNeighborTb[lastSlot][j]->scale(rowInv, 1.0f);
        }
    }

    const f32 counter = 1.0f;

    for (u64 tag : { J2D_TAG("t_t00"), J2D_TAG("f_t00"), J2D_TAG("t_t01"),
                     J2D_TAG("g_zbtn_n"), J2D_TAG("g_z_t_n"),
                     J2D_TAG("w_btn_n2"), J2D_TAG("w_btn_n3"),
                     J2D_TAG("w_p_t_n1"), J2D_TAG("w_p_t_n") }) {
        counterScaleLeaves(mpBackScreen->search(tag), counter);
    }
}

void dMenuCust_Settings_c::setRowVisible(int slot, bool visible) {
    for (CPaneMgr* pPane : {mpMenuBarPane[slot], mpMenuSelBackPane[slot], mpMenuBarShadowPane[slot], mpMenuBarTextPane[slot]}) {
        if (pPane == nullptr)
            continue;
        visible ? pPane->show() : pPane->hide();
    }
}

void dMenuCust_Settings_c::updateAllSlotText() {
    finishValueSlide();

    const NavFrame& f     = activeFrame();
    const int       total = visibleListCount();

    for (int slot = 0; slot < MENU_VISIBLE_SLOTS; slot++) {
        const int absIdx = f.scrollOffset + slot;
        const bool occupied = absIdx < total;
        const bool selected = (slot == f.cursorSlot);

        mRowScale[slot] = g_drawHIO.mOptionScreen.mBarScale[selected ? 0 : 1];
        mpMenuBarShadowPane[slot]->scale(mRowScale[slot], mRowScale[slot]);
        mpMenuBarTextPane[slot]->scale(mRowScale[slot], mRowScale[slot]);

        mpMenuSlider[slot]->mpCircle->hide();
        mpMenuSlider[slot]->mDrawLine = false;

        setRowVisible(slot, occupied);

        if (!occupied) {
            for (int j = 0; j < 2; j++) {
                mpLabelTb[slot][j]->setString(0x40, "");
                mpValueTb[slot][j]->setString(0x40, "");
            }
            if (mpMenuBarFrame[slot])
                mpMenuBarFrame[slot]->setBlackWhite(mUnselBlack, mUnselWhite);
            continue;
        }

        std::visit([&](const auto& v) {
            using T = std::decay_t<decltype(v)>;
            if constexpr (std::is_same_v<T, MenuCategory>) {
                for (int j = 0; j < 2; j++)
                    mpLabelTb[slot][j]->setString(0x40, v.label);
                updateSlotText(slot, nullptr, true);
            } else {
                for (int j = 0; j < 2; j++)
                    mpLabelTb[slot][j]->setString(0x40, v.label);
                updateSlotText(slot, &v, false);
            }
        }, (*f.categoryList)[absIdx]);

        if (mpMenuBarFrame[slot]) {
            mpMenuBarFrame[slot]->setBlackWhite(
                selected ? mSelBlack   : mUnselBlack,
                selected ? mSelWhite   : mUnselWhite);
        }

        JUtility::TColor labelCol = selected ? g_drawHIO.mOptionScreen.mSelectColor : g_drawHIO.mOptionScreen.mUnselectColor;
        for (int j = 0; j < 2; j++) {
            mpLabelTb[slot][j]->setCharColor(labelCol);
            mpLabelTb[slot][j]->setGradColor(labelCol);
            mpLabelTb[slot][j]->setBlackWhite(
                selected ? mLabelSelBlack[j] : mLabelUnselBlack[j],
                selected ? mLabelSelWhite[j] : mLabelUnselWhite[j]);
        }

        JUtility::TColor valCol = selected ? COL_VALUE_SEL : COL_VALUE_UNSEL;
        for (int j = 0; j < 2; j++) {
            mpValueTb[slot][j]->setCharColor(valCol);
            mpValueTb[slot][j]->setGradColor(valCol);
        }
    }
}

void dMenuCust_Settings_c::updateSlotText(int slot, const MenuOption* opt, bool isCategory) {
    if (isCategory || opt == nullptr) {
        for (int j = 0; j < 2; j++)
            mpValueTb[slot][j]->setString(0x40, "Press A");
        return;
    }

    char buf[48];

    switch (opt->type) {
        case OptionType::Toggle: {
            bool on = opt->boolPtr  ? *opt->boolPtr
                    : opt->valuePtr ? (*opt->valuePtr != 0)
                    : false;
            for (int j = 0; j < 2; j++)
                mpValueTb[slot][j]->setString(0x40, on ? "On" : "Off");
            break;
        }
        case OptionType::Cycle: {
            const char* lbl = opt->currentLabel();
            for (int j = 0; j < 2; j++)
                mpValueTb[slot][j]->setString(0x40, lbl ? lbl : "");
            break;
        }
        case OptionType::Slider: {
            dMenu_Slider* sl = mpMenuSlider[slot];
            sl->mSettingMin = opt->sliderMin;
            sl->mSettingMax = opt->sliderMax;

            float val = 0.0f;
            bool  hasVal = false;

            if (opt->fvaluePtr) {
                val    = *opt->fvaluePtr;
                hasVal = true;
            } else if (opt->valuePtr) {
                val    = static_cast<float>(*opt->valuePtr);
                hasVal = true;
            }

            if (hasVal) {
                sl->setSliderPos(val);
                sl->mpCircle->show();
                sl->mDrawLine = true;

                if (opt->fvaluePtr) {
                    double rounded = std::round(val * 100.0) / 100.0;
                    snprintf(buf, sizeof(buf), "%.2f", rounded);
                    char* dot = strchr(buf, '.');
                    if (dot) {
                        char* end = buf + strlen(buf) - 1;
                        while (end > dot + 1 && *end == '0')
                            *end-- = '\0';
                    }
                    if (opt->unit == OptionUnit::Times) {
                        strncat(buf, "x", sizeof(buf) - strlen(buf) - 1);
                    } else if (opt->unit == OptionUnit::Percent) {
                        strncat(buf, "%", sizeof(buf) - strlen(buf) - 1);
                    }
                } else {
                    snprintf(buf, sizeof(buf), "%d", static_cast<int>(val));
                    if (opt->unit == OptionUnit::Times) {
                        strncat(buf, "x", sizeof(buf) - strlen(buf) - 1);
                    } else if (opt->unit == OptionUnit::Percent) {
                        strncat(buf, "%", sizeof(buf) - strlen(buf) - 1);
                    }
                }

                for (int j = 0; j < 2; j++)
                    mpValueTb[slot][j]->setString(0x40, buf);
            }
            break;
        }
        case OptionType::Action: {
            for (int j = 0; j < 2; j++)
                mpValueTb[slot][j]->setString(0x40, opt->actionText.c_str());
            break;
        }
        case OptionType::Rebind: {
            RF_InputBinding b = Config::input.bindings[opt->rebindAction][opt->rebindSlot];
            const char* name  = InputConfig::getBindingDisplayName(b);
            for (int j = 0; j < 2; j++)
                mpValueTb[slot][j]->setString(0x40, name);
            break;
        }
    }
}

void dMenuCust_Settings_c::updateCursorPos() {
    if (!mpDrawCursor)
        return;

    const int slot = activeFrame().cursorSlot;
    if (slot < 0 || slot >= MENU_VISIBLE_SLOTS || !mpMenuSelBackPane[slot])
        return;

    Vec pos = mpMenuSelBackPane[slot]->getGlobalVtxCenter(
        mpMenuSelBackPane[slot]->mPane, false, 0);
    mpDrawCursor->setPos(pos.x, pos.y, mpMenuSelBackPane[slot]->getPanePtr(), false);
    mpDrawCursor->setAlphaRate(1.0f);
    mpDrawCursor->onUpdateFlag();
}

void dMenuCust_Settings_c::drawArrows() {
    if (mFade < 1.0f || mStatus != MenuStatus::Active || mpMeterArrows == nullptr || atCategoryList() || visibleListCount() == 0)
        return;

    const OptionType type = activeOption().type;
    if (type != OptionType::Toggle && type != OptionType::Cycle && type != OptionType::Slider)
        return;

    const int slot = activeFrame().cursorSlot;
    if (slot < 0 || slot >= MENU_VISIBLE_SLOTS || !mpArrowL[slot] || !mpArrowR[slot])
        return;

    Vec left  = mpArrowL[slot]->getGlobalVtxCenter(mpArrowL[slot]->mPane, false, 0);
    Vec right = mpArrowR[slot]->getGlobalVtxCenter(mpArrowR[slot]->mPane, false, 0);
    left.x  += g_drawHIO.mOptionScreen.mArrowOffsetX_4x3;
    right.x -= g_drawHIO.mOptionScreen.mArrowOffsetX_4x3;

    const f32 width  = right.x - left.x;
    const f32 height = right.y - left.y;

    if (!cr::interp::isReplayDraw()) {
        mpMeterArrows->_execute(0);
    }
    mpMeterArrows->updateHaihaiInterp(cr::interp::drawAlpha());
    mpMeterArrows->drawHaihai(dMeterHaihai_c::DIR_LEFT_e | dMeterHaihai_c::DIR_RIGHT_e,
                              left.x + width / 2 - 5.0f + 4.3f,
                              left.y + height / 2 - 1.0f, width, height);
}

void dMenuCust_Settings_c::updateConfirmText() {
    if (!mConfirm.open)
        return;

    for (int i = 0; i < 2; i++) {
        bool sel = (static_cast<int>(mConfirm.selection) == i);
        J2DTextBox* tb = (J2DTextBox*)mpYesNoText[i]->getPanePtr();
        tb->setWhite(sel ? JUtility::TColor(0xff, 0xff, 0xff, 0xff)
                         : JUtility::TColor(0x96, 0x96, 0x96, 0xff));
    }

    int sec = (int)(mConfirm.revertFrames / 30.0f) + 1;
    if (sec < 1) sec = 1;
    char buf[48];
    snprintf(buf, sizeof(buf), "Reverting in %d seconds...", sec);
    mpWarning->field_0x20->setString(48, buf);
}

void dMenuCust_Settings_c::seCursor() const {
    Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_OPTION, nullptr, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
}

void dMenuCust_Settings_c::seChange() const {
    Z2GetAudioMgr()->seStart(Z2SE_SY_OPTION_SWITCH, nullptr, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
}

void dMenuCust_Settings_c::seConfirm() const {
    Z2GetAudioMgr()->seStart(Z2SE_FILE_SELECT_SUB, nullptr, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
}

void dMenuCust_Settings_c::seBack() const {
    Z2GetAudioMgr()->seStart(Z2SE_SY_MENU_BACK, nullptr, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
}