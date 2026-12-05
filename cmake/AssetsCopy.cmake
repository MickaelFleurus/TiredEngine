function(copy_assets_to_target target)
    copy_assets(${target} "$<TARGET_FILE_DIR:${target}>/assets")
endfunction()

function(copy_assets target destination)
    add_custom_target(${target}_CopyAssets
        COMMAND "${CMAKE_COMMAND}"
            -E rm -f "${destination}/.asset_sources"
        COMMAND "${CMAKE_COMMAND}"
            "-DSOURCE_DIR=${CMAKE_SOURCE_DIR}/engine/assets"
            "-DDESTINATION_DIR=${destination}"
            "-DEXCLUDED_RELATIVE_DIR=sprites"
            "-DSOURCE_MAP_FILE=${destination}/.asset_sources"
            -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/CopyDirectoryExcept.cmake"
        COMMAND "${CMAKE_COMMAND}"
            "-DSOURCE_DIR=${CMAKE_SOURCE_DIR}/game/assets"
            "-DDESTINATION_DIR=${destination}"
            "-DEXCLUDED_RELATIVE_DIR=sprites"
            "-DSOURCE_MAP_FILE=${destination}/.asset_sources"
            -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/CopyDirectoryExcept.cmake"
        COMMENT "Copying assets to ${destination}"
        VERBATIM
    )
    add_dependencies(${target} ${target}_CopyAssets)
endfunction()

function(write_asset_manifest target destination)
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND "${CMAKE_COMMAND}"
            "-DASSETS_DIR=${destination}"
            -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/WriteAssetManifest.cmake"
        COMMENT "Writing asset manifest"
        VERBATIM
    )
endfunction()
