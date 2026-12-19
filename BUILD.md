# Building Cinema Color

## Requirements

- Windows x64
- Visual Studio with MSVC C++ tools
- CMake 3.24 or newer
- Ninja
- Matching OBS Studio libobs SDK
- Matching Qt6 development SDK

Open an x64 Visual Studio Developer PowerShell.

Configure:

    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -Dlibobs_DIR="PATH_TO_LIBOBS_CMAKE" -DQt6_DIR="PATH_TO_QT6_CMAKE" -DCMAKE_PREFIX_PATH="DEPENDENCY_PREFIXES"

Build:

    cmake --build build

Stage the installation:

    cmake --install build --prefix package

Use OBS and Qt SDK versions matching the target OBS installation.

Do not distribute SDK binaries or private OBS configuration.