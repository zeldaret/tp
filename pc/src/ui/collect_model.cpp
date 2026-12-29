#include "cr/ui/collect_model.hpp"

#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include "JSystem/J2DGraph/J2DPane.h"
#include "JSystem/J3DGraphBase/J3DSys.h"
#include "JSystem/JKernel/JKRArchive.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "d/d_com_inf_game.h"
#include "d/d_file_select.h"
#include "d/d_kankyo.h"
#include "d/d_menu_collect.h"
#include "d/d_save.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_graphic.h"
#include "rainfall/render/backend.h"
#include "rainfall/render/rf/render.hpp"

#include <dolphin/gx.h>

#include <algorithm>
#include <atomic>
#include <memory>

extern bool g_inItem3DDrawMode;
void dKy_lightdir_set(f32 angle_x, f32 angle_y, Vec* out_dir_p);
void dKy_GXInitLightSpot(J3DLightInfo* light_p, f32 cutoff, u8 spot_type);
void dKy_GXInitLightDistAttn(J3DLightInfo* light_p, f32 param_1, f32 param_2, u8 distattn_type);

namespace cr::ui::collectModel {
    namespace {
        constexpr const char *kArchivePath = "/res/Layout/clctres.arc";
        constexpr u16 kTextureSize = 256;
        constexpr f32 kFrameSeconds = 1.0f / 30.0f;
        constexpr GXColor kTransparent = {0, 0, 0, 0};
        constexpr GXColor kOpaqueBlack = {0, 0, 0, 255};

        struct Stage {
            dFile_select3D_c model;
            J2DPane pane;
        };

        JKRArchive *sArchive = nullptr;
        JKRArchive *sGameArchive = nullptr;
        std::unique_ptr<Stage> sStage;
        Selection sLoaded;
        Selection sWanted;
        f32 sFrameTime = 0.0f;
        bool sFailed = false;
        std::atomic<bool> sShown = false;
        alignas(32) u8 sCopyTarget[kTextureSize * kTextureSize * 4];

        // Taken from m_Do_graphic.cpp setLight (static there).
        void setLight() {
            GXLightObj obj;
            GXInitLightPos(&obj, -35000.0f, 0.0f, -30000.0f);
            GXInitLightDir(&obj, 0.0f, 0.0f, 0.0f);
            GXInitLightColor(&obj, g_whiteColor);
            GXInitLightDistAttn(&obj, 0.0f, 0.0f, GX_DA_GENTLE);
            GXInitLightSpot(&obj, 0.0f, GX_SP_FLAT);
            GXLoadLightObjImm(&obj, GX_LIGHT0);
        }

        // d_kankyo.cp::dScnKy_env_light_c::settingTevStruct
        // modified: camera dont exist so black at the origin
        void setCollectLight(dKy_tevstr_c &tevstr) {
            tevstr.Type = 13;
            tevstr.Material_use_fg = 124;
            tevstr.TevColor = {0, 0, 0, 0};
            tevstr.TevKColor = {0, 0, 0, 0};
            tevstr.mLightMode = 0;

            for (int i = 0; i < 6; i++) {
                J3DLightInfo &light = *tevstr.mLights[i].getLightInfo();
                if (i == 0) {
                    light.mLightPosition = {-37000.0f, 18800.0f, 500.0f};
                    light.mColor = {85, 90, 100, light.mColor.a};
                } else if (i == 1) {
                    light.mLightPosition = {18000.0f, -6500.0f, -10000.0f};
                    light.mColor = {100, 65, 40, light.mColor.a};
                } else {
                    light.mColor = {0, 0, 0, light.mColor.a};
                }

                dKy_GXInitLightSpot(&light, 90.0f, 0);
                dKy_GXInitLightDistAttn(&light, 100000.0f, 0.99999f, 3);
                dKy_lightdir_set(0.0f, 0.0f, &light.mLightDirection);
                light.mLightDirection.x = -light.mLightDirection.x;
                light.mLightDirection.y = -light.mLightDirection.y;
                light.mLightDirection.z = -light.mLightDirection.z;
            }

            J3DLightInfo &eye = *tevstr.mLightObj.getLightInfo();
            eye.mLightPosition = {0.0f, 0.0f, 0.0f};
            eye.mLightDirection = g_env_light.field_0x1064;
            eye.mColor = {0, 0, 0, eye.mColor.a};
            eye.mCosAtten = {1.0f, 0.0f, 0.0f};
            eye.mDistAtten = {1.0f, 0.0f, 0.0f};

            tevstr.AmbCol = {40, 35, 30, 255};
            tevstr.FogCol = {255, 255, 255, 0};
            tevstr.mFogStartZ = 30000.0f;
            tevstr.mFogEndZ = 30000.0f;
        }

        bool mountArchive() {
            if (sArchive)
                return true;

            JKRHeap *heap = mDoExt_getArchiveHeap();
            if (!heap)
                return false;

            sArchive = JKRArchive::mount(kArchivePath, JKRArchive::MOUNT_MEM, heap, JKRArchive::MOUNT_DIRECTION_TAIL);
            if (!sArchive) {
                LOG_WARN("Could not mount {}", kArchivePath);
                return false;
            }
            sGameArchive = dComIfGp_getCollectResArchive();
            dComIfGp_setCollectResArchive(sArchive);
            return true;
        }

        bool buildModel() {
            if (!sStage)
                sStage = std::make_unique<Stage>();

            dFile_select3D_c &model = sStage->model;
            model.freeHeap();
            model.setBase2Pane(&sStage->pane);
            if (sWanted.kind == Kind::Mirror)
                model._create(static_cast<u8>(sWanted.pieces), 0);
            else
                model._create(0, static_cast<u8>(sWanted.pieces));
            if (!model.mpModel)
                return false;

            setCollectLight(model.mTevstr);
            sLoaded = sWanted;
            sFrameTime = 0.0f;
            return true;
        }

        bool ensureModel() {
            if (sFailed)
                return false;
            if (sStage && sStage->model.mpModel && sLoaded == sWanted)
                return true;

            if (!mountArchive() || !buildModel()) {
                LOG_WARN("Could not build the collect model from {}", kArchivePath);
                sFailed = true;
                return false;
            }
            return true;
        }

        // d_file_select.cpp::dFile_select3D_c::_move
        // hardcode 30 until DT and location changes
        void move(dFile_select3D_c &model, float dt) {
            cXyz position;
            const f32 centerX = mDoGph_gInf_c::getMinXF() + mDoGph_gInf_c::getWidthF() * 0.5f;
            const f32 centerY = FB_HEIGHT_BASE * 0.5f;
            model.toItem3Dpos(centerX + model.field_0x03b8.x, centerY + model.field_0x03b8.y, 720.0f, &position);
            model.field_0x03a4.set(position);
            model.field_0x03b0.set(0, 0, 0);

            sFrameTime = std::min(sFrameTime + dt, kFrameSeconds * 4.0f);
            while (sFrameTime >= kFrameSeconds) {
                model.animePlay();
                sFrameTime -= kFrameSeconds;
            }
            model.set_mtx();
        }

        // d_file_select.cpp::dFile_select3D_c::draw.
        void entry(dFile_select3D_c &model) {
            dComIfGd_setListItem3D();
            g_env_light.setLightTevColorType_MAJI(model.mpModel, &model.mTevstr);
            model.animeEntry();
            mDoExt_modelUpdateDL(model.mpModel);
            dComIfGd_setList();
        }

        // m_Do_graphic.cpp::drawItem3D.
        void drawItem3D(const Mtx view) {
            setLight();
            j3dSys.setViewMtx(view);
            g_inItem3DDrawMode = true;
            rainfall::render::setItem3DDrawMode(true);
            GXSetClipMode(GX_CLIP_DISABLE);
            dComIfGd_drawListItem3d();
            GXSetClipMode(GX_CLIP_ENABLE);
            g_inItem3DDrawMode = false;
            rainfall::render::setItem3DDrawMode(false);
            j3dSys.reinitGX();
        }

        void copyRegion(GXColor clearColor) {
            const u16 left = static_cast<u16>(FB_WIDTH / 2 - kTextureSize / 2);
            const u16 top = static_cast<u16>(FB_HEIGHT / 2 - kTextureSize / 2);
            GXSetCopyClear(clearColor, GX_MAX_Z24);
            GXSetTexCopySrc(left, top, kTextureSize, kTextureSize);
            GXSetTexCopyDst(kTextureSize, kTextureSize, GX_TF_RGBA8, GX_FALSE);
            GXCopyTex(sCopyTarget, GX_TRUE);
        }

        void drawToTexture(dFile_select3D_c &model, float dt) {
            f32 viewport[6];
            f32 projection[7];
            Mtx previousView;
            GXGetViewportv(viewport);
            GXGetProjectionv(projection);
            MTXCopy(j3dSys.getViewMtx(), previousView);

            j3dSys.drawInit();
            copyRegion(kTransparent);

            Mtx view;
            dMenu_Collect3D_c::setupItem3D(view);
            j3dSys.setViewMtx(view);
            move(model, dt);
            entry(model);

            GXSetAlphaUpdate(GX_TRUE);
            GXSetDstAlpha(GX_TRUE, 0xFF);
            drawItem3D(view);
            GXSetDstAlpha(GX_FALSE, 0);
            GXSetAlphaUpdate(GX_FALSE);

            copyRegion(kOpaqueBlack);
            dComIfGd_reset();

            GXSetViewport(viewport[0], viewport[1], viewport[2], viewport[3], viewport[4], viewport[5]);
            GXSetProjectionv(projection);
            j3dSys.setViewMtx(previousView);
        }

        bool backendSupported() {
            return g_rfBackend &&
                   (g_rfBackend->kind == rainfall::backend::Kind::Opengl || g_rfBackend->kind == rainfall::backend::Kind::Sdl3gpu);
        }
    }

    // d_file_select.cpp
    std::optional<Selection> selectionForSlot(const std::uint8_t *slot) {
        auto *save = reinterpret_cast<dSv_save_c *>(const_cast<std::uint8_t *>(slot));
        dSv_player_collect_c &collect = save->getPlayer().getCollect();

        int mirrorsCollected = 0;
        for (int i = 0; i < 4; i++) {
            if (!collect.isCollectMirror(i))
                break;
            mirrorsCollected++;
        }

        int crystalCollected = 0;
        for (int i = 0; i < 4; i++) {
            if (!collect.isCollectCrystal(i))
                break;
            crystalCollected++;
        }

        if ((crystalCollected == 0 && mirrorsCollected == 0) ||
            (save->getEvent().isEventBit(dSv_event_flag_c::M_071) && !collect.isCollectMirror(0)) ||
            (save->getEvent().isEventBit(dSv_event_flag_c::F_0354) && !collect.isCollectCrystal(3)))
            return std::nullopt;

        if (collect.isCollectCrystal(3) || mirrorsCollected == 0)
            return Selection{Kind::FusedShadow, crystalCollected};
        return Selection{Kind::Mirror, mirrorsCollected};
    }

    void show(Selection selection) {
        selection.pieces = std::clamp(selection.pieces, 1, 4);
        if (selection != sWanted)
            sFailed = false;
        sWanted = selection;
        sShown.store(true, std::memory_order_release);
    }

    void hide() {
        sShown.store(false, std::memory_order_release);
    }

    bool shown() {
        return sShown.load(std::memory_order_acquire);
    }

    void render(float dt) {
        if (!shown() || !backendSupported() || !ensureModel())
            return;
        drawToTexture(sStage->model, dt);
    }

    void release() {
        hide();
        sFailed = false;
        if (sStage)
            sStage->model.freeHeap();
        sStage.reset();
        if (!sArchive)
            return;
        if (dComIfGp_getCollectResArchive() == sArchive)
            dComIfGp_setCollectResArchive(sGameArchive);
        sArchive->unmount();
        sArchive = nullptr;
        sGameArchive = nullptr;
    }

    std::uintptr_t texture() {
        if (!shown() || !backendSupported())
            return 0;
        return static_cast<std::uintptr_t>(g_rfBackend->efbLookup(sCopyTarget, kTextureSize, kTextureSize));
    }

    std::uintptr_t resolve(std::string_view name) {
        return name == kImageName ? texture() : 0;
    }
}
