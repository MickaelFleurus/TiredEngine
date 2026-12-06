function(setup_ios_app)
    set(TIRED_HOST_ASSETS_DIR "" CACHE PATH
        "Assets folder built on the host with -DTIRED_ASSETS_ONLY=ON")
    if(NOT EXISTS "${TIRED_HOST_ASSETS_DIR}/asset_manifest.txt")
        message(FATAL_ERROR "TIRED_HOST_ASSETS_DIR must point to an assets "
            "folder built with -DTIRED_ASSETS_ONLY=ON; ios/build.sh does both.")
    endif()
    set(TIRED_IOS_TEAM "" CACHE STRING "Apple development team ID for signing")
    set(TIRED_IOS_BUNDLE_ID "com.potatothunder.breakout" CACHE STRING
        "Bundle identifier of the iOS app")

    add_executable(BreakoutExclamationMark MACOSX_BUNDLE src/main.cpp)
    target_link_libraries(BreakoutExclamationMark PRIVATE Angine_LIB Breakout_LIB)
    set_target_properties(BreakoutExclamationMark PROPERTIES
        OUTPUT_NAME "Breakout"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_SOURCE_DIR}/ios/Info.plist.in"
        MACOSX_BUNDLE_GUI_IDENTIFIER "${TIRED_IOS_BUNDLE_ID}"
        MACOSX_BUNDLE_BUNDLE_NAME "Breakout!"
        MACOSX_BUNDLE_BUNDLE_VERSION "1"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "0.1"
        XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "${TIRED_IOS_BUNDLE_ID}"
        XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2"
        XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Automatic"
        XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${TIRED_IOS_TEAM}"
    )
    add_custom_command(TARGET BreakoutExclamationMark POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_directory_if_different
            "${TIRED_HOST_ASSETS_DIR}"
            "$<TARGET_BUNDLE_CONTENT_DIR:BreakoutExclamationMark>/assets"
        COMMAND "${CMAKE_COMMAND}" -E rm -f
            "$<TARGET_BUNDLE_CONTENT_DIR:BreakoutExclamationMark>/assets/.asset_sources"
        COMMENT "Copying assets into the app bundle"
        VERBATIM
    )
endfunction()
