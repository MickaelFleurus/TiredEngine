function(setup_sdl3)
   
    find_package(SDL3 QUIET)
    if(NOT SDL3_FOUND)
        set(BUILD_SHARED_LIBS ON CACHE BOOL "Build dynamic" FORCE)
        FetchContent_Declare(
            SDL3
            GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
            GIT_TAG release-3.4.12
            SOURCE_DIR external/SDL3
        ) 
        if(IOS)
            set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build static" FORCE)
            set(SDL3_SHARED OFF CACHE BOOL "" FORCE)
            set(SDL3_STATIC ON CACHE BOOL "" FORCE)
        else()
            set(SDL3_SHARED ON CACHE BOOL "" FORCE)
            set(SDL3_STATIC OFF CACHE BOOL "" FORCE)
        endif()
        FetchContent_MakeAvailable(SDL3)
    endif()
endfunction()
