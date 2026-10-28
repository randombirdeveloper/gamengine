include(FetchContent)

find_package(SDL3 CONFIG QUIET)

if(NOT SDL3_FOUND)
    if(WIN32 AND MINGW AND CMAKE_SIZEOF_VOID_P EQUAL 8)
        FetchContent_Declare(
            sdl3_mingw_prebuilt
            URL "https://github.com/libsdl-org/SDL/releases/download/release-3.2.8/SDL3-devel-3.2.8-mingw.tar.gz"
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        )
        FetchContent_MakeAvailable(sdl3_mingw_prebuilt)
        find_package(SDL3 CONFIG REQUIRED
            PATHS "${sdl3_mingw_prebuilt_SOURCE_DIR}/x86_64-w64-mingw32/lib/cmake/SDL3"
            NO_DEFAULT_PATH
        )
    else()
        set(SDL_SHARED OFF CACHE BOOL "" FORCE)
        set(SDL_STATIC ON CACHE BOOL "" FORCE)
        set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
        set(SDL_TESTS OFF CACHE BOOL "" FORCE)
        FetchContent_Declare(
            SDL3
            GIT_REPOSITORY "https://github.com/libsdl-org/SDL.git"
            GIT_TAG "release-3.2.8"
            GIT_SHALLOW TRUE
        )
        FetchContent_MakeAvailable(SDL3)
    endif()
endif()

if(NOT TARGET SDL3::SDL3)
    message(FATAL_ERROR "SDL3::SDL3 target could not be resolved for isolated hardware backends.")
endif()
