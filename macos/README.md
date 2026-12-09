# macos/

Mac-only pieces of the native macOS (arm64) build; plan: `docs/features/macos_port.md`.

- `dxvk-macos.patch`: DXVK v3.2.1, d3d9 only, built natively on macOS arm64 against MoltenVK (Apple clang, SDL3 window system, `DXVK_WSI_DRIVER=SDL3`). Apply with `git apply macos/dxvk-macos.patch` in a DXVK v3.2.1 checkout with submodules (`git clone -b v3.2.1 --recurse-submodules https://github.com/doitsujin/dxvk`).
- Meson options used (as the Linux Dockerfile's DXVK block, plus a Homebrew prefix): `meson setup b --buildtype=release --prefix=<prefix> --libdir=lib -Dnative_sdl3=enabled -Dnative_sdl2=disabled -Dnative_glfw=disabled -Denable_d3d8=false -Denable_d3d9=true -Denable_d3d10=false -Denable_d3d11=false -Denable_dxgi=false`, then `ninja -C b install`. The spike used the Homebrew prefix `/opt/homebrew`, with SDL3, MoltenVK 1.4.2 and vulkan-loader 1.4.363 from Homebrew.
- `deps/build-deps.sh` builds the prebuilt libraries (SDL3, FFmpeg, vkd3d-shader, MoltenVK, Vulkan loader) into `third_party/macos-arm64/`. DXVK is not among them: `build.py --mac` runs `deps/build-deps.sh dxvk`, which builds it from the pinned commit + this patch into `build/macos-deps/dxvk`, rebuilding only when the patch, the pin, the recipe or SDL3 changes (first build needs network, git, meson, ninja, glslang).

## Building

`python build.py --mac` (extra arguments go to the build tool; `CMAKE_ARGS` adds cmake options, `-DPIRATES_MAC_DEPS=<dir>` moves the third-party prefix). `macos/CMakeLists.txt` is the Linux build's (`linux/CMakeLists.txt`) with Apple clang, arm64, deployment target 12.0 and `PIRATES_MACOS`; both include `linux/common.cmake` and build `linux/winshim`, `d3dx`, `miles` and `bink` as they are (their CMake files branch on `APPLE` where ld64 differs). `compat/pirates_macos.h` is the force-included prefix header (it includes `linux/compat/pirates_linux.h`). Prerequisites: Homebrew `bison`, `macos/deps/wine-headers.sh`, the libraries under `third_party/macos-arm64/<SDL3|ffmpeg|vkd3d-shader|moltenvk|vulkan-loader>/{include,lib}`, and meson, ninja and glslang for DXVK (built into `build/macos-deps/dxvk`; `-DDXVK_PREFIX=<dir>` through `CMAKE_ARGS` overrides) (a missing one is taken from Homebrew's prefix for headers and dylibs).

DXVK's log and shader cache: unless `DXVK_LOG_PATH` / `DXVK_SHADER_CACHE_PATH` are set (`run.sh` sets the log path to `build/macos`), the game puts them in `~/Library/Logs/pirates64/` and `~/Library/Caches/pirates64/dxvk/`.
