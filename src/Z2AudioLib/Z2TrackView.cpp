#include "Z2AudioLib/Z2TrackView.h"
#include "JSystem/JAudio2/JAISeqMgr.h"
#include "JSystem/JAudio2/JAUSoundTable.h"
#include "JSystem/JAudio2/JASCriticalSection.h"
#include "JSystem/JAudio2/JAISoundChild.h"

static const char OnOffDisp[2] = {'O', 'X'};

Z2TrackView::Z2TrackView(u8 playTrack, Z2TrackView::DispMode dispMode) : JAWWindow("TrackView", 600, 268) {
    JUT_ASSERT(18, playTrack < MAX_CATEGORY);

    m_playTrack = playTrack;
    field_0x3f4 = 0;
    m_trackCount = 0;
    m_dispMode = dispMode;

    for (u32 i = 0; i < MAX_CATEGORY; i++) {
        for (u32 j = 0; j < 32; j++) {
            field_0x3fc[i][j] = 0;
        }
    }
}

static u8 correct127(f32 value) {
    u8 rt = value * 127.0f;
    if (value <= 0.0f) {
        rt = 0;
    } else if (rt < 127) {
        rt++;
    }

    return rt;
}

void Z2TrackView::onDraw(JAWGraphContext* pCtx) {
    u8 sp9 = 0;
    u8 sp8 = 0;

    JAISeq* pSeq = getSeq(m_playTrack);

    static const char sDispMode[][10] = {
        "INNER",
        "OUTER",
        "PORT 0-7",
        "PORT 8-F",
    };
    pCtx->print(1, 0, "DispMode %d <%s>", m_dispMode, sDispMode[m_dispMode]);

    if (field_0x3f4 == 0) {
        pCtx->color(0, 0xFF, 0, 0xFF);
    } else {
        pCtx->color(0xFF, 0xFF, 0xFF, 0xFF);
    }
    pCtx->print(1, 1, "PlayTrack %d", m_playTrack);

    if (pSeq != NULL) {
        pCtx->print(13, 1, "ID:%08X", (u32)pSeq->getID());

        JAUSoundNameTable* instance = JASGlobalInstance<JAUSoundNameTable>::getInstance();
        if (instance != NULL) {
            pCtx->print(24, 1, "<%s>", instance->getName(pSeq->getID()));
        }

        m_trackCount = getTrackCount(m_playTrack);
    } else {
        m_trackCount = 16;
    }

    pCtx->color(JUtility::TColor(0xFF, 0x7F, 0x00, 0xFF), JUtility::TColor(0x00, 0x7F, 0x00, 0xFF));
    switch (m_dispMode) {
    case 0:
        pCtx->print(1, 2, "      MUTE BNK PRG VOL PAN PITCH  FX DOLBY NOTES");
        break;
    case 1:
        pCtx->print(1, 2, "      MUTE  VOL  PAN PITCH FX DOLBY OP-TRK");
        break;
    case 2:
        pCtx->print(1, 2, "        PORT  0    1    2    3    4    5    6    7");
        break;
    case 3:
        pCtx->print(1, 2, "        PORT  8    9    A    B    C    D    E    F");
        break;
    }

    for (int i = 0; i < 2; i++) {
        pCtx->color(0, 0xE0, 0x7F, 0xFF);
        if (pSeq != NULL) {
            JASCriticalSection sp3C;
            JASTrack* pTrack = pSeq->getTrack()->getChild(i);
            if (pTrack != NULL && pTrack->getStatus() == 1) {
                pCtx->locate(1, i + 4);
                pCtx->print("Branch %d - ", i);

                JASSoundParams params;
                JAISoundChild* child = pSeq->getChild(i);
                onDrawParams(pCtx, pTrack, params);
                sp8++;
            }
        }
    }

    for (int i = 0; i < m_trackCount; i++) {
        if (i == field_0x3f4 - 1) {
            pCtx->color(0, 0xFF, 0, 0xFF);
        } else {
            pCtx->color(0xFF, 0xFF, 0xFF, 0xFF);
        }

        pCtx->locate(1, i + sp8 + 4);
        pCtx->print("Track %02d %c ", i, OnOffDisp[field_0x3fc[m_playTrack][i]]);

        if (pSeq != NULL) {
            JASCriticalSection sp30;
            JASTrack* pTrack = pSeq->getChildTrack(i);
            if (pTrack != NULL && pTrack->getStatus() == 1) {
                JAISoundChild* child = pSeq->getChild(i);
                if (child != NULL) {
                    onDrawParams(pCtx, pTrack, child->mParams);
                }
            }
        }
    }

    pCtx->color(0, 0xC0, 0xC0, 0xFF);
    pCtx->print(1, 3, "Root Track ");

    if (pSeq != NULL) {
        JASCriticalSection sp24;
        JASTrack* pTrack = pSeq->getTrack();
        if (pTrack != NULL && pTrack->getStatus() == 1) {
            JAISoundParams& params = pSeq->getParams();
            JASSoundParams outParams;
            JASSoundParams inParams;
            params.mixOutAll(inParams, &outParams, 1.0f);
            onDrawParams(pCtx, pTrack, outParams);
        }
    }

    pCtx->color(0xFF, 0xFF, 0xFF, 0xFF);

    if (field_0x3f4 == 0) {
        pCtx->print(0, field_0x3f4 + 1, ">");
    } else {
        pCtx->print(0, sp8 + field_0x3f4 + 3, ">");
    }
}

void Z2TrackView::onTrigA(const JUTGamePad&) {
    if (field_0x3f4 > 0) {
        field_0x3fc[m_playTrack][field_0x3f4 - 1] ^= (u8)1;
        setMute((u8)m_playTrack, (u8)(field_0x3f4 - 1));
    }
}

void Z2TrackView::onTrigX(const JUTGamePad&) {
    if (m_dispMode < 3) {
        m_dispMode++;
    } else {
        m_dispMode = 0;
    }
}

void Z2TrackView::onTrigY(const JUTGamePad&) {
    if (m_dispMode != 0) {
        m_dispMode--;
    } else {
        m_dispMode = 3;
    }
}

void Z2TrackView::onTrigZ(const JUTGamePad&) {
    for (u8 i = 0; i < m_trackCount; i++) {
        field_0x3fc[m_playTrack][i] = 0;
        setMute((u8)m_playTrack, i);
    }
}

void Z2TrackView::onKeyLeft(const JUTGamePad&) {
    if (field_0x3f4 != 0) {
        return;
    }
    
    m_playTrack--;
    if (m_playTrack < 0) {
        m_playTrack = 7;
    }
}

void Z2TrackView::onKeyRight(const JUTGamePad&) {
    if (field_0x3f4 != 0) {
        return;
    }
    
    m_playTrack++;
    if (m_playTrack >= 8) {
        m_playTrack = 0;
    }
}

void Z2TrackView::onKeyUp(const JUTGamePad&) {
    if (field_0x3f4 > 0) {
        field_0x3f4--;
    } else {
        field_0x3f4 = m_trackCount;
    }
}

void Z2TrackView::onKeyDown(const JUTGamePad&) {
    if (field_0x3f4 < m_trackCount) {
        field_0x3f4++;
    } else {
        field_0x3f4 = 0;
    }
}

void Z2TrackView::onPadProc(const JUTGamePad&) {
    JAISeqMgr* instance = JASGlobalInstance<JAISeqMgr>::getInstance();
    if (instance != NULL) {
        JSUList<JAISeq>* list = instance->getSeqList();
        for (JSULink<JAISeq>* i = list->getFirst(); i != NULL; i = i->getNext()) {
            JAISeq* pSeq = i->getObject();
            for (u8 j = 0; j < m_trackCount; j++) {
                setMute(pSeq->getCategory(), j);
            }
        }
    }
}

void Z2TrackView::setMute(int param_0, int param_1) {
    JAISeq* pSeq = getSeq(param_0);
    if (pSeq == NULL) {
        return;
    }

    f32 var_f31 = 1.0f;
    if (field_0x3fc[param_0][param_1] != 0) {
        var_f31 = 0.0f;
    }

    JASTrack* pTrack = pSeq->getChildTrack(param_1);
    JAISoundChild* pChild;
    if (pTrack != NULL) {
        pChild = pSeq->getChild(param_1);
        if (pChild != NULL) {
            pChild->mMove.moveVolume(var_f31, 0);
            return;
        }
    }
}

JAISeq* Z2TrackView::getSeq(int param_0) {
    JAISeqMgr* instance = JASGlobalInstance<JAISeqMgr>::getInstance();
    if (instance == NULL) {
        return NULL;
    }

    JSUList<JAISeq>* list = instance->getSeqList();
    JSULink<JAISeq>* i;
    for (i = list->getFirst(); i != NULL; i = i->getNext()) {
        if (param_0 == i->getObject()->getCategory()) {
            return i->getObject();
        }
    }

    return NULL;
}

int Z2TrackView::getTrackCount(int param_0) {
    JAISeq* pSeq = getSeq(param_0);
    if (pSeq == NULL) {
        return 0;
    }

    int count = 0;
    {
        JASCriticalSection sp10;
        for (int i = 0; i < 32; i++) {
            JASTrack* pTrack = pSeq->getChildTrack(i);
            if (pTrack != NULL) {
                count++;
            }
        }
    }

    return count;
}

void Z2TrackView::onDrawParams(JAWGraphContext* pCtx, const JASTrack* track, const JASSoundParams& params) {
    switch (m_dispMode) {
    case 0:
        pCtx->print("%3d %3d %3d %3d %2.3f %3d %3d   %2d",
            track->getBankNumber(),
            track->getProgNumber(),
            correct127(track->getVolume()),
            correct127(track->getPan()),
            track->getPitch(),
            correct127(track->getFxmix()),
            correct127(track->getDolby()),
            getChannelCount(track));
        break;
    case 1: {
        int count = 0;
        for (u32 i = 0; i < 16; i++) {
            if (track->getChild(i) != NULL) {
                count++;
            }
        }

        pCtx->print("%2.2f %2.2f %2.2f %2.2f %2.2f   %2d",
            params.mVolume,
            params.mPan,
            params.mPitch,
            params.mFxMix,
            params.mDolby,
            count);
        break;
    }
    case 2:
        pCtx->print("%04x %04x %04x %04x %04x %04x %04x %04x",
            track->getPort(0),
            track->getPort(1),
            track->getPort(2),
            track->getPort(3),
            track->getPort(4),
            track->getPort(5),
            track->getPort(6),
            track->getPort(7));
        break;
    case 3:
        pCtx->print("%04x %04x %04x %04x %04x %04x %04x %04x",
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
}

int Z2TrackView::getChannelCount(const JASTrack* track) {
    JUT_ASSERT(381, track);

    JASCriticalSection sp10;
    int count = 0;
    for (u32 i = 0; i < 16; i++) {
        JASTrack* child = track->getChild(i);
        if (child != NULL) {
            count += getChannelCount(child);
        }
    }

    count += track->getChannelCount();
    return count;
}
