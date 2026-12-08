# macos/

Mac-only pieces of the native macOS (arm64) build; plan: `docs/features/macos_port.md`.

- `dxvk-macos.patch`: DXVK v3.1.1, d3d9 only, built natively on macOS arm64 against MoltenVK (Apple clang, SDL3 window system, `DXVK_WSI_DRIVER=SDL3`). Apply with `git apply macos/dxvk-macos.patch` in a DXVK v3.1.1 checkout with submodules (`git clone -b v3.1.1 --recurse-submodules https://github.com/doitsujin/dxvk`).
- Meson options used (as the Linux Dockerfile's DXVK block, plus a Homebrew prefix): `meson setup b --buildtype=release --prefix=<prefix> --libdir=lib -Dnative_sdl3=enabled -Dnative_sdl2=disabled -Dnative_glfw=disabled -Denable_d3d8=false -Denable_d3d9=true -Denable_d3d10=false -Denable_d3d11=false -Denable_dxgi=false`, then `ninja -C b install`. The spike used the Homebrew prefix `/opt/homebrew`, with SDL3, MoltenVK 1.4.2 and vulkan-loader 1.4.363 from Homebrew.
- A full dependency build script (SDL3, FFmpeg, vkd3d-shader, DXVK, MoltenVK, Vulkan loader) comes later.
