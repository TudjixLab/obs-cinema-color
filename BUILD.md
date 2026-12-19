# Building Tudjix Lab Cinema Color

## Requirements

- Windows x64
- Visual Studio with MSVC C++ tools
- CMake 3.24 or newer
- Ninja
- Configured and built OBS Studio source tree
- Matching OBS dependencies and Qt6 development SDK

## Prepare OBS SDK

Obtain OBS Studio source code matching the target OBS version:

https://github.com/obsproject/obs-studio

Follow the official OBS build instructions:

https://github.com/obsproject/obs-studio/wiki/Build-Instructions

Build OBS and retain its source tree, build directory,
dependency packages and Qt6 SDK.

## Build Cinema Color

Clone this repository and open an x64 Visual Studio
Developer PowerShell.

Run:

    .\scripts\build.ps1 `
        -ObsSourceDir "C:/SDK/obs-studio" `
        -ObsBuildDir "C:/SDK/obs-studio/build_x64" `
        -ObsDepsDir "C:/SDK/obs-studio/.deps/OBS-DEPS-DIRECTORY" `
        -Qt6Dir "C:/SDK/obs-studio/.deps/QT-DEPS-DIRECTORY/lib/cmake/Qt6"

Replace the example paths with your actual SDK directories.

The script configures, compiles and stages the plugin into out/.

## Important dependency details

- SIMDe is supplied by the OBS dependency package.
- FindSIMDe.cmake is supplied by OBS in cmake/finders.
- CMAKE_MODULE_PATH must include this directory.
- SIMDe_INCLUDE_DIR points to the dependency include directory.
- w32-pthreads is resolved from the OBS build directory.
- Use forward slashes in paths passed to CMake.

## Verified build environment

- OBS Studio 32.2.2 target
- Windows x64
- Visual Studio 2026
- MSVC 19.51
- CMake 4.3.1
- Ninja
- SIMDe 0.8.2

OBS dependency directories used during verification:

    obs-deps-2026-07-15-x64
    obs-deps-qt6-2026-07-15-x64

A clean clone of release v1.0.0 was successfully compiled
against the existing OBS SDK.

A complete SDK bootstrap on a fresh machine has not been verified.

## End users

Users installing the compiled release do not need Visual Studio,
CMake, Ninja, SIMDe SDK or Qt development packages.