file(GLOB_RECURSE Angine_SRC CONFIGURE_DEPENDS src/*.cpp)
add_library(Angine_LIB STATIC ${Angine_SRC})
target_include_directories(Angine_LIB PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(Angine_LIB PUBLIC
    SDL3::SDL3
    SDL3_image::SDL3_image
    Vulkan::Vulkan
    GPUOpen::VulkanMemoryAllocator
    imgui
    glm::glm
    magic_enum::magic_enum
    nlohmann_json::nlohmann_json
    msdfgen::msdfgen
    msdf-atlas-gen::msdf-atlas-gen
    freetype
    TiredPackerReadingLib
)

if(APPLE)
    find_library(METAL_FRAMEWORK Metal REQUIRED)
    find_library(FOUNDATION_FRAMEWORK Foundation REQUIRED)
    find_library(QUARTZCORE_FRAMEWORK QuartzCore REQUIRED)
    find_library(IOSURFACE_FRAMEWORK IOSurface REQUIRED)
    target_link_libraries(Angine_LIB PUBLIC
        ${METAL_FRAMEWORK} ${FOUNDATION_FRAMEWORK}
        ${QUARTZCORE_FRAMEWORK} ${IOSURFACE_FRAMEWORK})
endif()

add_subdirectory(tests)
