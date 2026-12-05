if(NOT DEFINED ASSETS_DIR)
    message(FATAL_ERROR "ASSETS_DIR is required")
endif()

set(manifest "${ASSETS_DIR}/asset_manifest.txt")
file(GLOB_RECURSE asset_files LIST_DIRECTORIES false RELATIVE "${ASSETS_DIR}"
    "${ASSETS_DIR}/*")
list(REMOVE_ITEM asset_files "asset_manifest.txt" ".asset_sources")
list(SORT asset_files)

string(TIMESTAMP stamp "%Y%m%d%H%M%S" UTC)
string(RANDOM LENGTH 8 suffix)
string(JOIN "\n" listing ${asset_files})
file(WRITE "${manifest}" "${stamp}-${suffix}\n${listing}\n")
