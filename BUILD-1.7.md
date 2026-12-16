# Building Shadow Boost for Skyrim 1.7.104 (SKSE 2.3.x)

This branch (`skyrim-1.7.104`) rebuilds `ShadowBoost.dll` against **CommonLibSSE-NG 13.1.0** so it supports the Skyrim 1.7.x (SSEv5) Address Library and SKSE 2.3.x.

## Changes vs. upstream
- `cmake/XSEPlugin.cmake`: allow building CommonLibSSE-NG from source (`-DCommonLibPath=...`), fix case-sensitive `Version.rc.in` path, add `directxtk` / `spdlog::spdlog` linkage, and guard MSVC-only IPO flags behind Visual Studio generators.
- `cmake/cross/directxtkConfig.cmake`: header-only DirectXTK stand-in for `clang-cl` + `xwin` cross-builds.
- `include/PCH.h` & `src/XSEPlugin.cpp`: define `SKSEAPI` fallback (`__cdecl`), move SKSE plugin exports out of the precompiled header to avoid duplicate symbols with `clang-cl`, and call `SKSE::AllocTrampoline(64)` once in `Load()` instead of calling `AllocTrampoline(14)` twice per hook (which fails under CommonLibSSE-NG 13.1 with `Failed to handle allocation request`).
- `include/ENB/`: vendor standard ENBSeries API headers (`ENBSeriesAPI.h`, `ENBSeriesSDK.h`, `AntTweakBar.h`) so the cross-build compiles standalone without external vcpkg ports.
- Hook audit & live verification: verified all Address Library IDs (`36564`, `77226`, `105631`, `390962`) and both mid-function call hooks (`36564 + 0x3E` → ID `69510`, `77226 + 0x2BC` → ID `77649`) hit exact `E8` `CALL` instructions in `SkyrimSE.exe` 1.7.104; live-verified on Skyrim 1.7.104 (SKSE 2.3.1) through `Init3D` + DXGI swapchain vtable detour with zero crashes.

## Cross-compiling on macOS/Linux (clang-cl + xwin)
```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_SKYRIM=ON -DBUILD_TESTS=OFF \
  -DCMAKE_TOOLCHAIN_FILE=<CommonLibSSE-NG>/cmake/toolchain-linux-clangcl.cmake \
  -DXWIN_SYSROOT=<xwin-out> -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL \
  -DCommonLibPath=<CommonLibSSE-NG> \
  -Dspdlog_DIR=<spdlog-cmake-dir> \
  -Ddirectxtk_DIR=$PWD/cmake/cross \
  -DDIRECTXTK_INCLUDE_DIR=<DirectXTK>/Inc \
  -DRAPIDCSV_INCLUDE_DIRS=<rapidcsv>/src \
  -DSIMPLEINI_INCLUDE_DIRS=<simpleini> \
  "-DCMAKE_CXX_FLAGS=-I<xbyak> -I<simpleini> -I<json>/include -Wno-invalid-offsetof"
cmake --build build -j
```
