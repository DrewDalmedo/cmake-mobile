cmake_minimum_required(VERSION 3.22)

# The minimum iOS version has to be known before project() probes the toolchain.
if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "15.0" CACHE STRING "Minimum iOS version")
endif()

project(HelloSDL VERSION 1.0.0 LANGUAGES C)

# ---- SDL ---------------------------------------------------------------------
# SDL is built from source (external/SDL is a git submodule) with the same
# compiler and flags as the app, which is what makes one CMakeLists.txt work
# for every platform.

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/external/SDL/CMakeLists.txt")
    message(FATAL_ERROR
        "external/SDL is empty. Fetch the SDL submodule first:\n"
        "  git submodule update --init --depth 1")
endif()

# On Android, SDL's Java code loads libSDL3.so by name, so SDL must be a shared
# library there. Everywhere else it is linked statically, giving a single
# self-contained binary with nothing to copy next to it.
if(ANDROID)
    set(SDL_SHARED ON)
    set(SDL_STATIC OFF)
else()
    set(SDL_SHARED OFF)
    set(SDL_STATIC ON)
endif()

add_subdirectory(external/SDL EXCLUDE_FROM_ALL)

# ---- App ---------------------------------------------------------------------

set(APP_SOURCES
    src/main.c
)

if(ANDROID)
    # An Android app has no executable. SDLActivity (Java) loads libmain.so and
    # calls the SDL_main() symbol that <SDL3/SDL_main.h> defines in main.c.
    add_library(HelloSDL SHARED ${APP_SOURCES})
    set_target_properties(HelloSDL PROPERTIES OUTPUT_NAME main)
else()
    # WIN32 makes a GUI-subsystem .exe (no console window) on Windows and
    # MACOSX_BUNDLE makes a .app bundle on iOS. Each is ignored elsewhere.
    add_executable(HelloSDL WIN32 MACOSX_BUNDLE ${APP_SOURCES})
endif()

target_link_libraries(HelloSDL PRIVATE SDL3::SDL3)

set_target_properties(HelloSDL PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(HelloSDL PRIVATE /W4)
else()
    target_compile_options(HelloSDL PRIVATE -Wall -Wextra)
endif()

# ---- iOS app bundle ----------------------------------------------------------

if(IOS)
    # Keep this in sync with applicationId in android/app/build.gradle.kts.
    set(APP_BUNDLE_ID "com.example.hellosdl")

    set_target_properties(HelloSDL PROPERTIES
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/ios/Info.plist.in"
        MACOSX_BUNDLE_BUNDLE_NAME "Hello SDL"
        MACOSX_BUNDLE_GUI_IDENTIFIER "${APP_BUNDLE_ID}"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "${APP_BUNDLE_ID}"
        XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2" # 1 = iPhone, 2 = iPad
    )
endif()
