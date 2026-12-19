#include "Z2AudioLib/Z2SeView.h"
#include "Z2AudioLib/Z2SoundInfo.h"
#include "Z2AudioLib/Z2Audience.h"
#include "JSystem/JAudio2/JAUSoundTable.h"
#include "JSystem/JAudio2/JAUSoundInfo.h"
#include "JSystem/JAudio2/JAISeMgr.h"

extern const char gIdModeName[][14];
extern const char dispModeName[][16];

// NONMATCHING: something weird with the Z2SoundInfo stuff
void Z2EntrySeView::onDraw(JAWGraphContext* pCtx) {
    JAUSoundNameTable* snt_instance = JASGlobalInstance<JAUSoundNameTable>::getInstance();
    JAUSoundInfo* soundinfo_instance = JASGlobalInstance<JAUSoundInfo>::getInstance();
    JAISeMgr* semgr_instance = JASGlobalInstance<JAISeMgr>::getInstance();

    if (field_0x3ed == 1) {
        pCtx->color(0xFF, 0x00, 0x00, 0xFF);
    } else {
        pCtx->color(0xFF, 0xFF, 0xFF, 0xFF);
    }
    onDrawAudibleDisp(pCtx);

    pCtx->color(0xFF, 0xFF, 0xFF, 0xFF);
    if (snt_instance != NULL) {
        pCtx->print(0, 1, "ID:%s CAT:%s DISP:%d(%s)",
            gIdModeName[field_0x3f4],
            snt_instance->getGroupName(field_0x3f8 << 0x10),
            field_0x3f0,
            dispModeName[field_0x3f0]);
    } else {
        pCtx->print(0, 1, "CAT:%d DISP:%d", field_0x3f8, field_0x3f0);
    }

    int var_r25 = 0;
    int sp50 = 0;
    int sp4C = 0;

    JAISeCategoryArrangement sp60;
    semgr_instance->getCategoryArrangement(&sp60);
    int sp48 = sp60.mItems[field_0x3f8].mMaxActiveSe + sp60.mItems[field_0x3f8].mMaxInactiveSe;

    for (JSULink<JAISe>* i = semgr_instance->getCategory(field_0x3f8)->getSeList()->getFirst(); i != NULL; i = i->getNext()) {
        JAISe* pSe = i->getObject();
        JASTrack* track;

        if (i->getObject()->getTrack()->getStatus() != 1) {
            pCtx->color(0x7F, 0xCD, 0x7F, 0xFF);
            sp4C++;
        } else {
            pCtx->color(0xB1, 0xFF, 0xB1, 0xFF);
            sp50++;
            sp4C++;
        }

        switch (field_0x3f0) {
        case 0:
            pCtx->print(0, cInfoLine + var_r25, "%2x:%s", var_r25, getSeIDName(pSe->getID()));
            break;
        case 1:
            pCtx->print(0, cInfoLine + var_r25, "%2x:%s Pri:%08x Hd:%d Ab:%d",
                var_r25, getSeIDName(pSe->getID()),
                pSe->getSePriority(),
                pSe->isHandleAttached(),
                pSe->hasAudible());
            break;
        case 2:
            onDrawAudibleInfo(pCtx, pSe, var_r25);
            break;
        case 3:
            pCtx->print(0, cInfoLine + var_r25, "%2x:%s SInfo SwBit:%08x",
                var_r25, getSeIDName(pSe->getID()),
                ((Z2SoundInfo*)soundinfo_instance)->getSwBit(pSe->getID()));
            break;
        case 4:
            if (pSe->hasAudible()) {
                pCtx->print(0, cInfoLine + var_r25, "%s WPs:%6.0f %6.0f %6.0f",
                    getSeIDName(pSe->getID()),
                    pSe->getAudible()->getPos().x,
                    pSe->getAudible()->getPos().y,
                    pSe->getAudible()->getPos().z);
            } else {
                pCtx->print(0, cInfoLine + var_r25, "%2x:%s WPs:NO-AUDIBLE", getSeIDName(pSe->getID()));
            }
            break;
        case 5:
            track = pSe->getTrack();
            pCtx->print(0, cInfoLine + var_r25, "%2x:%s %04x %04x %04x %04x %04x %04x %04x %04x",
                var_r25, getSeIDName(pSe->getID()),
                track->getPort(0),
                track->getPort(1),
                track->getPort(2),
                track->getPort(3),
                track->getPort(4),
                track->getPort(5),
                track->getPort(6),
                track->getPort(7));
            break;
        case 6:
            track = pSe->getTrack();
            pCtx->print(0, cInfoLine + var_r25, "%2x:%s %04x %04x %04x %04x %04x %04x %04x %04x",
                var_r25, getSeIDName(pSe->getID()),
                track->getPort(8),
                track->getPort(9),
                track->getPort(10),
                track->getPort(11),
                track->getPort(12),
                track->getPort(13),
                track->getPort(14),
                track->getPort(15));
            break;
        }

        var_r25++;
    }

    pCtx->color(0xFF, 0xFF, 0xFF, 0xFF);
    pCtx->print(0, 2, "Play:%2d  Entry:%2d  Rest:%2d  Rest-AllJAISe:%3d",
        sp50,
        sp4C,
        sp4C - sp48,
        JASPoolAllocObject<JAISe>::getFreeMemCount());
}

void Z2EntrySeView::onDrawAudibleDisp(JAWGraphContext* pCtx) {
    pCtx->color(JUtility::TColor(0x00, 0x7F, 0xFF, 0xFF), JUtility::TColor(0x00, 0xFF, 0x7F, 0xFF));
    pCtx->print(0, 0, "Z2Audible View (camera:%d/%d)", field_0x3ee, 1);
}

void Z2EntrySeView::onDrawAudibleInfo(JAWGraphContext* pCtx, JAISe* pSe, long param_2) {
    if (pSe->hasAudible()) {
        Z2Audible* audible = (Z2Audible*)pSe->getAudible();
        Z2AudibleChannel* channel = audible->getChannel(field_0x3ee);
        if (channel != NULL) {
            Z2AudibleRelPos* var_r29 = &channel->field_0x14;
            f32 var_f31 = channel->field_0x14.field_0x10;
            pCtx->print(0, cInfoLine + param_2, "%s CPs:%d:%6.0f %6.0f %6.0f %6.0f",
                getSeIDName(pSe->getID()),
                field_0x3ee,
                var_r29->field_0x00.x,
                var_r29->field_0x00.y,
                var_r29->field_0x00.z,
                var_f31);
        } else {
            pCtx->print(0, cInfoLine + param_2, "%s CPs:%d NO-CHANNEL",
                getSeIDName(pSe->getID()), field_0x3ee);
        }
    } else {
        pCtx->print(0, cInfoLine + param_2, "%s CPs:NO-AUDIBLE",
            getSeIDName(pSe->getID()));
    }
}

void Z2EntrySeView::onTrigA(const JUTGamePad& pad) {
    if (++field_0x3ee >= 1) {
        field_0x3ee = 0;
    }
}

void Z2PlaySeView::onDrawAudibleDisp(JAWGraphContext* pCtx) {
    pCtx->color(JUtility::TColor(0x00, 0x7F, 0x7F, 0xFF), JUtility::TColor(0x00, 0xFF, 0x7F, 0xFF));
    pCtx->print(0, 0, "Z2Audible View (camera:%d/%d)", field_0x3ee, 1);
}

void Z2PlaySeView::onDrawAudiblePosInfo(JAWGraphContext* pCtx, JAISe* pSe, long param_2, u32 param_3) {
    if (pSe->hasAudible()) {
        Z2Audible* audible = (Z2Audible*)pSe->getAudible();
        Z2AudibleChannel* channel = audible->getChannel(field_0x3ee);
        if (channel != NULL) {
            Z2AudibleRelPos* var_r29 = &channel->field_0x14;
            f32 var_f31 = channel->field_0x14.field_0x10;
            pCtx->print(0, 4 + param_2, "%2d:%s CPs:%d %6.0f %6.0f %6.0f Dist:%6.0f",
                param_3,
                getSeIDName(pSe->getID()),
                field_0x3ee,
                var_r29->field_0x00.x,
                var_r29->field_0x00.y,
                var_r29->field_0x00.z,
                var_f31);
        } else {
            pCtx->print(0, 4 + param_2, "%2d:%s CPs:%d NO CHANNEL",
                param_3,
                getSeIDName(pSe->getID()),
                field_0x3ee);
        }
    } else {
        pCtx->print(0, 4 + param_2, "%2d:%s CPs:NO AUDIBLE",
            param_3,
            getSeIDName(pSe->getID()));
    }
}

void Z2PlaySeView::onDrawAudibleParamInfo(JAWGraphContext* pCtx, JAISe* pSe, long param_2, u32 param_3) {
    if (pSe->hasAudible()) {
        Z2Audible* audible = (Z2Audible*)pSe->getAudible();
        Z2AudibleChannel* channel = audible->getChannel(field_0x3ee);
        if (channel != NULL) {
            JASSoundParams params(channel->mParams);
            pCtx->print(0, 4 + param_2, "%2d:%s Prm:%d %1.2f %1.2f %1.2f %1.2f %1.2f %1.2f",
                param_3,
                getSeIDName(pSe->getID()),
                field_0x3ee,
                params.mVolume,
                params.mPan,
                params.mPitch,
                params.mFxMix,
                params.mDolby,
                channel->field_0x34);
        } else {
            pCtx->print(0, 4 + param_2, "%2d:%s Prm:%d NO CHANNEL",
                param_3,
                getSeIDName(pSe->getID()),
                field_0x3ee);
        }
    } else {
        pCtx->print(0, 4 + param_2, "%2d:%s Prm:NO AUDIBLE",
            param_3,
            getSeIDName(pSe->getID()));
    }
}

void Z2PlaySeView::onTrigA(const JUTGamePad& pad) {
    if (++field_0x3ee >= 1) {
        field_0x3ee = 0;
    }
}
