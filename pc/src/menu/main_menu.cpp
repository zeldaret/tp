#include "d/dolzel.h"

#include "cr/menu/main_menu.hpp"

#include "cr/menu/custom_settings.hpp"

#include "d/d_com_inf_game.h"
#include "d/d_drawlist.h"
#include "cr/core/render/ortho.hpp"
#include "d/d_file_select.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "m_Do/m_Do_audio.h"

#include "cr/utility/log.hpp"

#ifdef __SWITCH__
#include <atomic>

extern "C" std::atomic<bool> g_rfSwitchShouldClose;
#else
#include <SDL3/SDL_events.h>
#endif

#include <algorithm>

CR_FILENAME_LOGGER();

namespace cr::menu::main_menu {

namespace {

    constexpr int kSlotCount = 3;

    enum Item {
        ITEM_CONTINUE,
        ITEM_SETTINGS,
        ITEM_QUIT,
    };

    constexpr const char* kLabels[kSlotCount] = {"Continue", "Settings", "Quit"};

    constexpr u64 kTextTags[kSlotCount] = {J2D_TAG("m_txt_00"), J2D_TAG("m_txt_01"), J2D_TAG("m_txt_02")};

    constexpr u64 kSlotDecorTags[kSlotCount][3] = {
        {J2D_TAG("w_nun00"), J2D_TAG("w_book00"), J2D_TAG("w_bk_h00")},
        {J2D_TAG("w_nun01"), J2D_TAG("w_book01"), J2D_TAG("w_bk_h01")},
        {J2D_TAG("w_nun02"), J2D_TAG("w_book02"), J2D_TAG("w_bk_h02")},
    };

    constexpr int kFadeFrames = 8;

    enum class Phase {
        Closed,
        Menu,
        Settings,
    };

    enum class SettingsStage {
        FadeToBlack,
        FadeIn,
        Active,
        FadeOut,
    };

    class BlackOverlay : public dDlst_base_c {
    public:
        BlackOverlay() {
            ResTIMG* pImage = static_cast<ResTIMG*>(dComIfGp_getMain2DArchive()->getResource('TIMG', "tt_block8x8.bti"));
            mpPicture = new J2DPicture(pImage);
            mpPicture->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(0, 0, 0, 0xFF));
        }

        ~BlackOverlay() {
            delete mpPicture;
        }

        void setAlpha(f32 alpha) {
            mAlpha = alpha;
        }

        void draw() override {
            J2DGrafContext* pContext = dComIfGp_getCurrentGrafPort();
            mpPicture->setAlpha(static_cast<u8>(0xFF * mAlpha));

            cr::render::ortho::fullWidthOrtho(pContext);
            mpPicture->draw(mDoGph_gInf_c::getMinXF(), mDoGph_gInf_c::getMinYF(),
                            mDoGph_gInf_c::getWidthF(), mDoGph_gInf_c::getHeightF(),
                            false, false, false);
            cr::render::ortho::resetOrtho(pContext);
        }

    private:
        J2DPicture* mpPicture = nullptr;
        f32 mAlpha = 0.0f;
    };

    Phase sPhase = Phase::Closed;
    bool sAvailable = false;
    bool sShown = false;
    SettingsStage sStage = SettingsStage::FadeToBlack;
    f32 sFadeFrame = 0.0f;
    f32 sOverlayAlpha = 0.0f;
    bool sRevealing = false;
    BlackOverlay* sOverlay = nullptr;
    dMenuCust_Settings_c* sSettings = nullptr;

    J2DTextBox* labelBox(dFile_select_c& rFileSelect, int slot) {
        return static_cast<J2DTextBox*>(rFileSelect.fileSel.Scr->search(kTextTags[slot]));
    }

    void setSlotDecorVisible(dFile_select_c& rFileSelect, int slot, bool visible) {
        for (u64 tag : kSlotDecorTags[slot]) {
            J2DPane* pPane = rFileSelect.fileSel.Scr->search(tag);
            if (pPane == nullptr) {
                continue;
            }
            visible ? pPane->show() : pPane->hide();
        }

        if (visible) {
            rFileSelect.mSelFilePane_Book_l[slot]->show();
        } else {
            rFileSelect.mSelFilePane_Book_l[slot]->hide();
        }
    }

    void applyFileSelectStickParams(dFile_select_c& rFileSelect) {
        rFileSelect.stick->setWaitParm(2, 2, 1, 1, 0.9f, 0.5f, 0, 0x2000);
        rFileSelect.stick->setFirstWaitTime(0);
        rFileSelect.stick->init();
    }

    void setLabelsVisible(dFile_select_c& rFileSelect, bool visible) {
        for (int slot = 0; slot < kSlotCount; slot++) {
            visible ? labelBox(rFileSelect, slot)->show() : labelBox(rFileSelect, slot)->hide();
        }
    }

    void resetRows(dFile_select_c& rFileSelect) {
        rFileSelect.mSelIcon->setAlphaRate(0.0f);

        for (int slot = 0; slot < kSlotCount; slot++) {
            rFileSelect.mSelFilePanes[slot]->reinit();
            rFileSelect.mSelFilePanes[slot]->getPanePtr()->clearAnmTransform();
            rFileSelect.field_0x00e0[slot] = 0;
        }
    }

    void restartSlideIn(dFile_select_c& rFileSelect) {
        rFileSelect.dataSelectInAnmSet();
        rFileSelect.modoruTxtDispAnmInit(0);
        rFileSelect.headerTxtSet(0xFFFF, 0, 0);
        rFileSelect.field_0x021e = 0;
        rFileSelect.mDataSelProc = dFile_select_c::DATASELPROC_DATA_SELECT_IN;
    }

    void applyLabelScale(dFile_select_c& rFileSelect) {
        f32 inv = mDoGph_gInf_c::getInvScale();

        for (int slot = 0; slot < kSlotCount; slot++) {
            J2DTextBox* pBox = labelBox(rFileSelect, slot);
            if (pBox == nullptr) {
                continue;
            }
            pBox->setBasePosition(J2DBasePosition_4);
            pBox->scale(inv, 1.0f);
        }
    }

    void applyMenuRows(dFile_select_c& rFileSelect) {
        for (int slot = 0; slot < kSlotCount; slot++) {
            rFileSelect.mFileInfoDatBasePane[slot]->setAlpha(0);
            rFileSelect.mFileInfoNoDatBasePane[slot]->setAlpha(0);
            setSlotDecorVisible(rFileSelect, slot, false);
        }
        setLabelsVisible(rFileSelect, true);
        applyLabelScale(rFileSelect);
    }

    void leaveMenu(dFile_select_c& rFileSelect) {
        sPhase = Phase::Closed;

        setLabelsVisible(rFileSelect, false);
        for (int slot = 0; slot < kSlotCount; slot++) {
            setSlotDecorVisible(rFileSelect, slot, true);
        }

        resetRows(rFileSelect);
        restartSlideIn(rFileSelect);
    }

    void openSettings(dFile_select_c& rFileSelect) {
        sSettings = new dMenuCust_Settings_c(dComIfGp_getCollectResArchive(), rFileSelect.stick);
        sSettings->setFade(0.0f);
        sStage = SettingsStage::FadeToBlack;
        sFadeFrame = 0;
        sOverlayAlpha = 0.0f;
        sPhase = Phase::Settings;
    }

    void closeSettings(dFile_select_c& rFileSelect) {
        sSettings->_close();
        sSettings->_delete();
        delete sSettings;
        sSettings = nullptr;

        applyFileSelectStickParams(rFileSelect);
        sPhase = Phase::Menu;
        sOverlayAlpha = 1.0f;
        sRevealing = true;
    }

    void quit() {
#ifdef __SWITCH__
        g_rfSwitchShouldClose.store(true, std::memory_order_release);
#else
        SDL_Event event{};
        event.type = SDL_EVENT_QUIT;
        SDL_PushEvent(&event);
#endif
    }

}  // namespace

bool isCustomSettings() {
    return sPhase == Phase::Settings && sSettings != nullptr;
}

void init(dFile_select_c& rFileSelect) {
    J2DTextBox* pReference = static_cast<J2DTextBox*>(rFileSelect.fileSel.Scr->search(J2D_TAG("f_kete")));

    sAvailable = true;
    for (int slot = 0; slot < kSlotCount; slot++) {
        J2DTextBox* pBox = labelBox(rFileSelect, slot);
        if (pBox == nullptr) {
            sAvailable = false;
            continue;
        }

        if (pReference != nullptr) {
            pBox->setFont(pReference->getFont());
        }
        pBox->setString(0x40, kLabels[slot]);
        pBox->hide();
    }

    if (!sAvailable) {
        LOG_WARN("Main menu layout patch is missing; using the stock file select");
    }

    sPhase = Phase::Closed;
    sShown = false;
}

void shutdown() {
    delete sOverlay;
    sOverlay = nullptr;
    sOverlayAlpha = 0.0f;
    sRevealing = false;

    if (sSettings != nullptr) {
        sSettings->_delete();
        delete sSettings;
        sSettings = nullptr;
    }
    sPhase = Phase::Closed;
}

void show(dFile_select_c& rFileSelect) {
    sShown = true;
    if (!sAvailable) {
        return;
    }

    sPhase = Phase::Menu;
    applyMenuRows(rFileSelect);
}

bool canReturn() {
    return sAvailable && sShown && sPhase == Phase::Closed;
}

void back(dFile_select_c& rFileSelect) {
    mDoAud_seStart(Z2SE_SY_CURSOR_CANCEL, NULL, 0, 0);

    sPhase = Phase::Menu;

    resetRows(rFileSelect);
    restartSlideIn(rFileSelect);
    rFileSelect.mSelectNum = ITEM_CONTINUE;
    applyMenuRows(rFileSelect);
}

bool hasShown() {
    return sShown;
}

bool isOpen() {
    return sPhase == Phase::Menu;
}

void confirm(dFile_select_c& rFileSelect) {
    mDoAud_seStart(Z2SE_FILE_SELECT_SUB, NULL, 0, 0);

    switch (rFileSelect.mSelectNum) {
    case ITEM_CONTINUE:
        leaveMenu(rFileSelect);
        break;
    case ITEM_SETTINGS:
        openSettings(rFileSelect);
        break;
    case ITEM_QUIT:
        quit();
        break;
    }
}

bool updateSettings(dFile_select_c& rFileSelect) {
    if (sPhase == Phase::Menu) {
        applyLabelScale(rFileSelect);
    }

    if (sRevealing) {
        sOverlayAlpha -= DELTA_TIME / kFadeFrames;
        if (sOverlayAlpha <= 0.0f) {
            sOverlayAlpha = 0.0f;
            sRevealing = false;
        }
        return true;
    }

    if (sPhase != Phase::Settings || sSettings == nullptr) {
        return false;
    }

    rFileSelect.stick->checkTrigger();

    switch (sStage) {
    case SettingsStage::FadeToBlack:
        sSettings->_open();
        sOverlayAlpha = std::min(sOverlayAlpha + DELTA_TIME / kFadeFrames, 1.0f);
        if (sOverlayAlpha >= 1.0f && !sSettings->isOpening()) {
            sStage = SettingsStage::FadeIn;
            sFadeFrame = 0;
        }
        break;
    case SettingsStage::FadeIn:
        sFadeFrame = std::min(sFadeFrame + DELTA_TIME, static_cast<f32>(kFadeFrames));
        sSettings->setFade(sFadeFrame / kFadeFrames);
        if (sFadeFrame >= kFadeFrames) {
            sSettings->setFade(1.0f);
            sStage = SettingsStage::Active;
        }
        break;
    case SettingsStage::Active:
        sSettings->_move();
        if (sSettings->isDone()) {
            sStage = SettingsStage::FadeOut;
        }
        break;
    case SettingsStage::FadeOut:
        sFadeFrame = std::max(sFadeFrame - DELTA_TIME, 0.0f);
        sSettings->setFade(sFadeFrame / kFadeFrames);
        if (sFadeFrame <= 0) {
            closeSettings(rFileSelect);
        }
        break;
    }
    return true;
}

bool isSettingsOpaque() {
    return sPhase == Phase::Settings && sSettings != nullptr && sStage != SettingsStage::FadeToBlack;
}

void drawSettings() {
    if (!isSettingsOpaque()) {
        return;
    }

    sSettings->setDraw();
}

void drawOverlay() {
    if (sOverlayAlpha <= 0.0f) {
        return;
    }

    if (sOverlay == nullptr) {
        sOverlay = new BlackOverlay();
    }

    sOverlay->setAlpha(sOverlayAlpha);
    dComIfGd_set2DOpa(sOverlay);
}

}  // namespace cr::menu::main_menu
