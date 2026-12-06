function(setup_moltenvk_ios)
    set(TIRED_VULKAN_SDK "$ENV{VULKAN_SDK}" CACHE PATH
        "The macOS folder of the Vulkan SDK, as in VULKAN_SDK")
    set(TIRED_MOLTENVK_XCFRAMEWORK
        "${TIRED_VULKAN_SDK}/../iOS/lib/MoltenVK.xcframework" CACHE PATH
        "MoltenVK.xcframework from the Vulkan SDK's iOS folder")
    if(NOT EXISTS "${TIRED_MOLTENVK_XCFRAMEWORK}")
        message(FATAL_ERROR "MoltenVK.xcframework not found at "
            "${TIRED_MOLTENVK_XCFRAMEWORK}. Set VULKAN_SDK or "
            "TIRED_MOLTENVK_XCFRAMEWORK.")
    endif()
    find_path(TIRED_VULKAN_INCLUDE_DIR vulkan/vulkan.h
        PATHS "${TIRED_VULKAN_SDK}/include"
              "${TIRED_VULKAN_SDK}/../iOS/include"
        NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
    if(NOT TIRED_VULKAN_INCLUDE_DIR)
        message(FATAL_ERROR "Vulkan headers not found in ${TIRED_VULKAN_SDK}")
    endif()

    add_library(Vulkan::Vulkan INTERFACE IMPORTED GLOBAL)
    target_include_directories(Vulkan::Vulkan INTERFACE
        "${TIRED_VULKAN_INCLUDE_DIR}")
    target_link_libraries(Vulkan::Vulkan INTERFACE
        "${TIRED_MOLTENVK_XCFRAMEWORK}"
        "-framework Metal"
        "-framework Foundation"
        "-framework QuartzCore"
        "-framework IOSurface"
        "-framework UIKit"
    )
    message(STATUS "MoltenVK will be linked from ${TIRED_MOLTENVK_XCFRAMEWORK}")
endfunction()

function(setup_vulkan)
    # Find Vulkan package
    if(ANDROID)
        find_package(Vulkan REQUIRED)
        return()
    endif()
    if(IOS)
        setup_moltenvk_ios()
        return()
    endif()
    find_package(Vulkan REQUIRED COMPONENTS glslc)
    
    if(NOT Vulkan_FOUND)
        message(FATAL_ERROR "Vulkan SDK not found. Please install the Vulkan SDK from https://vulkan.lunarg.com/")
    endif()
    
    message(STATUS "Vulkan found: ${Vulkan_INCLUDE_DIRS}")
    message(STATUS "Vulkan library: ${Vulkan_LIBRARIES}")
    
    if(Vulkan_glslc_FOUND)
        message(STATUS "glslc found: ${Vulkan_GLSLC_EXECUTABLE}")
    endif()
    
    # On macOS, ensure MoltenVK is found
    if(APPLE)
        if(NOT Vulkan_LIBRARY)
            message(FATAL_ERROR "MoltenVK not found. Please install Vulkan SDK for macOS from https://vulkan.lunarg.com/sdk/home#mac")
        endif()
        message(STATUS "MoltenVK will be used on macOS")
        
        # MoltenVK requires specific frameworks on macOS
        find_library(METAL_FRAMEWORK Metal)
        find_library(FOUNDATION_FRAMEWORK Foundation)
        find_library(QUARTZCORE_FRAMEWORK QuartzCore)
        find_library(IOSURFACE_FRAMEWORK IOSurface)
        
        if(TARGET Vulkan::Vulkan)
            target_link_libraries(Vulkan::Vulkan INTERFACE
                ${METAL_FRAMEWORK}
                ${FOUNDATION_FRAMEWORK}
                ${QUARTZCORE_FRAMEWORK}
                ${IOSURFACE_FRAMEWORK}
            )
        endif()
    endif()
endfunction()