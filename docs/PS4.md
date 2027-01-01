# Rayman 2: The Great Escape — PlayStation 4 Port

A native 64-bit PlayStation 4 port of [Torisutan/rayman2-pc-sdl](https://github.com/Torisutan/rayman2-pc-sdl), built with the [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) (`x86_64-pc-freebsd12-elf`). Verified working on real PlayStation 4 hardware.

## Features

- **Native PS4 Platform Layer (`Rayman2.exe/src/PS4/`):**
  - No SDL3 dependency and no external renderer `.prx` modules — `GliGL3`, `WAVMWBVR`, and `APMmxBVR` are statically linked into `eboot.bin`.
  - **Graphics (`GliGL3vf.dll/src/device/ogl_dev.c`, `ogl_draw.c`):** Hardware-accelerated **Pigletv2VSH + ShaccVSH** (`EGL 1.4`) renderer with automatic OpenGL ES 2.0 (`#version 100`) and OpenGL ES 3.0 path selection. Renders at native **1920×1080** 16:9 widescreen with decoupled frame rate (`R2_HIGH_FRAMERATE`).
  - **Audio (`WAVMWBVR.dll/src/ps4_sndwave.c`):** Native `libSceAudioOut` backend outputting **48 kHz 16-bit stereo PCM** (256-frame hardware grain) with real-time linear-interpolated resampling from Rayman 2's software mixer (`WAVMWBVR`) and ADPCM music/voice streamer (`APMmxBVR`).
  - **DualShock 4 (`Rayman2.exe/src/PS4/ps4_ino.c`):** Direct `libScePad` input with calibrated analog deadzones, D-pad and right-stick camera control, hotplug recovery, native **rumble** wired to Rayman 2's vibration scripts, **dynamic Lightbar feedback** (golden glow in gameplay, flash on heavy impact, blue when paused), and PlayStation button prompts in Port Options.
  - **Native UI & Diagnostics (`ps4_erm.c`, `ps4_errlog.c`, `ps4_main.c`):** Native `sceMsgDialog` prompts for missing game data or Piglet modules, clean startup/error logs at `/data/rayman2/logs/rayman2.log`, and an async-signal-safe crash handler writing `/data/rayman2/logs/crash.log`.

## Installation on PlayStation 4

> **No copyrighted files are included.** You must supply your own PC (GOG) copy of *Rayman 2: The Great Escape* and your console's Piglet/Shacc modules.

1. **Install the PKG:**
   Install `IV0000-RAYM00002_00-RAYMAN2PS4PORT00.pkg` on a jailbroken PS4 (GoldHEN / HEN) via Package Installer.
2. **Copy Game Data (PC / GOG):**
   Copy the `Data/` folder from your PC installation of *Rayman 2: The Great Escape* to one of the following locations (searched in order):
   - **Internal HDD (recommended):** `/data/rayman2/Data/` (so `/data/rayman2/Data/Game.dsb` exists)
   - **USB Drive (`usb0` / `usb1`):** `/mnt/usb0/rayman2/Data/`
   - **Bundled in PKG:** `/app0/assets/rayman2/Data/`
3. **Install Piglet & Shacc Modules:**
   Place `libScePigletv2VSH.sprx` and `libSceShaccVSH.sprx` (the same pair used by RetroArch and other OpenGL ES PS4 homebrew) in:
   - `/data/self/system/common/lib/libScePigletv2VSH.sprx`
   - `/data/self/system/common/lib/libSceShaccVSH.sprx`

   *(Additional fallback paths checked automatically: `/app0/sce_module/`, `/data/rayman2/sce_module/`, `/data/rayman2/`, and `/<sandbox>/common/lib/`.)*
4. **Saves, Settings & Logs:**
   - Config (`ubi.ini`), Port Options, and save games: `/data/rayman2/user/`
   - Skin files of your own (`.r2skin`): `/data/rayman2/user/Skins/`
   - Runtime log: `/data/rayman2/logs/rayman2.log`

## DualShock 4 Controls

| Button | In Game | In Menus |
|---|---|---|
| Left Stick / D-Pad | Move | Navigate |
| **Cross (✕)** | Jump / Helicopter | Confirm |
| **Circle (◯)** | — | Back |
| **Square (□)** | Shoot (hold to charge) | — |
| **Triangle (△)** | First-person look (or L1 + R1) | — |
| **L1 / R1**, Right Stick | Rotate camera left / right | Scroll list |
| **R2** | Strafe | — |
| **Options** | Pause menu | Back |
| **Touchpad Click** | J key action | — |

All gameplay buttons can be rebound in **Port Options** from the main menu.

## Building from Source

### Prerequisites

- [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) with `OO_PS4_TOOLCHAIN` set (defaults to `/opt/OpenOrbis-PS4-Toolchain`)
- LLVM `clang` and `ld.lld` (e.g. `brew install llvm lld` on macOS, or `clang lld` on Linux)
- CMake 3.20+, Ninja, Python 3

### Build

```bash
./tools/ps4/build_ps4.sh
```

Or configure and build directly with CMake:

```bash
cmake -S . -B build-ps4 -G Ninja \
  --toolchain tools/ps4-orbis.cmake \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-ps4
```

### Build Outputs

- `build-ps4/Release/Rayman2.elf` — Linked PS4 PIE ELF
- `build-ps4/Rayman2.oelf` — Orbis ELF (verified `R_X86_64_GLOB_DAT=0` by `build_ps4.sh`)
- `build-ps4/ps4_pkg/eboot.bin` — Signed FSELF (`paid=0x3800000000000035`, Piglet VSH `authinfo`)
- `build-ps4/IV0000-RAYM00002_00-RAYMAN2PS4PORT00.pkg` — Installable PS4 fake PKG (`CATEGORY=gde`, `FORMAT=obs`, 24-bit RGB `icon0.png`)

### Deploying via FTP (GoldHEN)

```bash
curl -T build-ps4/IV0000-RAYM00002_00-RAYMAN2PS4PORT00.pkg \
  ftp://<PS4_IP>:2121/data/pkg/IV0000-RAYM00002_00-RAYMAN2PS4PORT00.pkg
```

## Architecture & PS4-Specific Notes

- **OpenOrbis / FreeBSD 9 ABI Compatibility:**
  - `pthread_mutexattr_t` is padded to 32 bytes (8-byte aligned) in `ps4_sndwave.c` and `ps4_mmg.c` to match Sony `libkernel.so`'s 8-byte pointer ABI.
  - `PS4_tdstOrbisStat` in `Rayman2.exe/src/LDR/Specif/U_script.c` matches the Orbis kernel's 2-byte `mode_t` `struct stat` layout (`st_size` at offset `0x48`).
  - FreeBSD/Orbis signal constants (`SIGBUS=10`, `SIGSYS=12`, `SA_SIGINFO=0x40`, `SA_RESETHAND=0x04`) are used directly in `ps4_main.c`.
- **Piglet Display & Packaging:**
  - `ORBIS_SYSMODULE_INTERNAL_VIDEO_OUT` is explicitly loaded alongside `USER_SERVICE`, `PAD`, `AUDIOOUT`, and `SYSTEM_SERVICE` before Piglet initializes.
  - `sce_sys/pic1.png` is intentionally omitted from the PKG so the splash background cannot stay overlaid on top of Piglet's `GnmCompositor` surface.
  - `eglSwapInterval(dpy, 0)` is set prior to `eglCreateWindowSurface` to avoid the Piglet swap-interval-1 stall.
  - Relative paths are always resolved explicitly against the detected game root (`/data/rayman2`) in `U_files.c`.

## Credits

- [Torisutan/rayman2-pc-sdl](https://github.com/Torisutan/rayman2-pc-sdl) & [rayman2-pc-decomp](https://github.com/Torisutan/rayman2-pc-decomp) — Decompiled engine, 64-bit wide levels, `GliGL3`, and portable sound drivers
- [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) — PS4 homebrew SDK & packaging tools
- PS4 homebrew community (`flatz`, `RetroArch`, `OpenOrbis`, `spyro-vita`) for Piglet documentation and hardware findings
