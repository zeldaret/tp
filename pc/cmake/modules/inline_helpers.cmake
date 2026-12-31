foreach(_name IN ITEMS
    _ZL18s16_data_ratio_setssf
    _ZL22kankyo_color_ratio_sethhfhhfsf
    _Z21fpcLy_SetCurrentLayerP11layer_class
    _Z23dKy_SunMoon_Light_Checkv
    _ZNK15renderingAmap_c11getDispTypeEv
    _Z18dKy_calc_color_setP11_GXColorS10P15color_RGB_classS2_S2_S2_ffS_f
    _ZN16mDoExt_McaMorfSO12getTransformEtP16J3DTransformInfo
    _ZL30kankyo_color_ratio_calc_commonsf
    _ZL17fl_data_ratio_setfff
    _ZN15dCcMassS_HitInf12ClearPointerEv
    _ZNK15renderingAmap_c13isRendAllRoomEv
    _ZNK15renderingAmap_c11getStayTypeEv
    _Z15fpcLy_RootLayerv
    _Z23dKy_GXInitLightDistAttnP12J3DLightInfoffh
    _Z19dKy_GXInitLightSpotP12J3DLightInfofh
    _ZN12daObjCarry_c4dataEv
    _Z23dKy_light_influence_colP8_GXColorf
    _ZL23kankyo_color_ratio_calcP8_GXColor11_GXColorS10f
    _ZN7daSus_c6data_c5checkERK4cXyz
    _ZN14dEvt_control_c7convPIdEj
    _ZN14dFlower_data_c9deleteAnmEv
    _ZN22dCcD_GAtTgCoCommonBase12ClrActorInfoEv
    _ZN4dCcS7GetRankEh
    _ZN22dCcD_GAtTgCoCommonBase18SubtractEffCounterEv
    _Z12mDoMtx_ZrotSPA4_fs
    _Z16dKy_lightdir_setffP3Vec
    _ZL28float_kankyo_color_ratio_setffffffff
    _Z21dKy_lightswitch_checkP30stage_pure_lightvec_info_classc
    _ZL12getArcHeaderP10JKRArchive
    _ZN7daSus_c6data_c5checkEP10fopAc_ac_c
    _ZL11vectle_calcP10DOUBLE_POSP4cXyz
)
    target_compile_options(courage PRIVATE
        "SHELL:$<$<COMPILE_LANG_AND_ID:CXX,Clang,AppleClang>:-mllvm -force-remove-attribute=${_name}:noinline>")
endforeach()
