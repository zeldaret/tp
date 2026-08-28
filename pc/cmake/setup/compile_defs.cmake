# =============================================================================
# Preprocessor Definitions & App Metadata
# =============================================================================

target_compile_definitions(courage PRIVATE
    PLATFORM_PC=1
    "APP_NAME=\"${APP_NAME}\""
    "APP_VERSION=\"${APP_VERSION}\""
    "MAC_BUNDLE_ID=\"${MAC_BUNDLE_ID}\""
)
