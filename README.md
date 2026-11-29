# rayman2-pc-sdl

A portable engine for **Rayman 2: The Great Escape**, built from the decompiled PC source.

This is a fork of [rayman2-pc-decomp](https://github.com/Torisutan/rayman2-pc-decomp), which
rebuilds the retail `Rayman2.exe` (GOG release) byte for byte with the original 1999 toolchain.
This fork takes that source further: it builds with current compilers, removes the copy
protection, fixes the original engine's bugs and adds modern display support. The long-term goal is
a multiplatform engine (Windows, Linux, macOS, later homebrew targets such as PSP and Wii U).

The original engine structure stays: module split (`GAM`, `GLI`, `SND`, `MMG`, ...), names, file
layout, data structures and coding style. Every departure is listed with its reason in
[docs/DEVIATIONS.md](docs/DEVIATIONS.md).

You need your own copy of the game. This repository contains no game data and no executables.

## Status (v0.3.0)

- Builds with current MSVC as a 32-bit Windows exe; runs the whole game with the retail game
  data and the install's renderer and sound DLLs.
- Copy protection removed at the source (no CD check, no tamper checks).
- DPI aware; widescreen with Hor+ 3D and 4:3 UI at any resolution (16:9, 16:10, ...).
- Original engine crashes fixed, faster loading, HUD at the screen edges at wide modes.
- The Direct3D 6 renderer is built into the exe (`GLI_DllFile=GliDX6`); an optional SDL build
  (window, input, timers through SDL) is the first step towards other platforms.
- Linux (32-bit x86, SDL3, OpenGL 3.3 renderer): starts, shows the menu and plays levels; packages
  as AppImage, `.deb` and an AUR `PKGBUILD` (see [Linux](#linux)).
- Every change is measured with a regression harness: a fixed input sequence, the engine state
  hashed every frame, compared against a recorded baseline.

See [CHANGELOG.md](CHANGELOG.md) for the details and [docs/ROADMAP.md](docs/ROADMAP.md) for what
comes next.

## Linux

The Linux packages hold the engine, its OpenGL 3.3 renderer module and a launcher; no game data.
They play the data of your own copy of the game (GOG release). Download them from
[Releases](https://github.com/Torisutan/rayman2-pc-sdl/releases):

- **AppImage** (`rayman2-pc-sdl-VERSION-i686.AppImage`): any distribution; brings its own SDL3.
  Make it executable (`chmod +x`) and run it.
- **`.deb`** (`rayman2-pc-sdl_VERSION_i386.deb`, Debian 13 / Ubuntu 26.04 or later):
  `sudo dpkg --add-architecture i386 && sudo apt update && sudo apt install ./rayman2-pc-sdl_*_i386.deb`
- **Arch Linux:** `tools/linux/PKGBUILD` (`makepkg -si`; needs the `multilib` repository).

The engine is a 32-bit program, so it needs the system's 32-bit C library, OpenGL driver and
window and audio libraries. The `.deb` and the AUR package pull them in. For the AppImage, the
simplest way is the distribution's 32-bit SDL3 package, which depends on them: Arch `lib32-sdl3`
(and `lib32-mesa`, or your driver's lib32 package), Debian/Ubuntu `libsdl3-0:i386`.

First start: tell the launcher where the game is, once.

```
rayman2-pc-sdl --setup /path/to/Rayman2           # an installed game folder (holds Data/)
rayman2-pc-sdl --setup setup_rayman_2_*.exe       # the GOG offline installer (needs innoextract)
rayman2-pc-sdl                                    # play
rayman2-pc-sdl --where                            # print the game folder in use
```

The installer is extracted to `~/.local/share/games/Rayman 2`, only what the game reads (`Data/`,
`DLL/Snd_Cpa.ini`, `ubi.ini`). The game folder is only read: settings and saves go to the user's
folders (below). `RAYMAN2_GAME_DIR` overrides the game folder.

## Building

Prebuilt: download `Rayman2.exe` from [Releases](https://github.com/Torisutan/rayman2-pc-sdl/releases)
(needs the Visual C++ 2015-2022 x86 redistributable). To build it yourself:

Requirements (not included):
- Visual Studio 2022 or later with the C++ x86 tools, CMake 3.20+, Python 3.
- Visual C++ 6.0, only for `DINPUT.LIB` (current SDKs ship only the DirectInput 8 library).

Create `local.json` in the repository root:

```json
{ "vc6": "C:\\path\\to\\VC6" }
```

Then:

```
cmake -S . -B build-cmake -A Win32
cmake --build build-cmake --config Release
```

Copy `build-cmake/Release/Rayman2.exe` into your game folder (keep a backup of the original). The
game reads `ubi.ini` from its own folder, as current installs ship it.

CMake options (all on by default):

| Option | Define | Effect |
|---|---|---|
| `R2_NO_PROTECTION` | `RAYMAN2_NO_PROTECTION` | Copy protection excluded |
| `R2_LOCAL_UBIINI` | `RAYMAN2_LOCAL_UBIINI` | `ubi.ini` from the game folder, not the Windows folder |
| `R2_WIDESCREEN` | `RAYMAN2_WIDESCREEN` | Hor+ 3D view and 4:3 UI at wide resolutions |
| `R2_LANGUAGE_ONCE` | `RAYMAN2_LANGUAGE_ONCE` | Language screen only until a language was chosen (`LanguageChosen=1` in `ubi.ini`) |
| `R2_ADVANCED_SETTINGS` | `RAYMAN2_ADVANCED_SETTINGS` | "Advanced Settings" page in place of the website entry; its "Dreamcast levels" entry needs `DCDATA/` (the data folder of your own Dreamcast disc) in the game folder; the levels are not read yet |
| `R2_REGRESS` | `RAYMAN2_REGRESS` | Regression harness (inactive unless started by `tools/regress.py`) |

SDL3 backend (work in progress, off by default): `R2_USE_SDL` (`USE_SDL`) takes the window and
events from SDL3, with the engine loop on the main thread. SDL3 comes from Visual Studio's vcpkg
in manifest mode (`vcpkg.json`) and is linked statically:

```
cmake -S . -B build-sdl -A Win32 -DR2_USE_SDL=ON -DVCPKG_TARGET_TRIPLET=x86-windows-static-md ^
      -DCMAKE_TOOLCHAIN_FILE="%VCINSTALLDIR%vcpkg\scripts\buildsystems\vcpkg.cmake"
cmake --build build-sdl --config Release
```

SDL builds keep `ubi.ini`, options and saves per user (`R2_USER_FOLDER`, `RAYMAN2_USER_FOLDER`,
on): Windows `Documents\UbiSoft\Rayman 2`; Linux `ubi.ini` and `Options/` in
`$XDG_CONFIG_HOME/UbiSoft/Rayman 2`, `SaveGame/` in `$XDG_DATA_HOME/UbiSoft/Rayman 2`. The first
start copies the game folder's files there once. A file named `portable.txt` in the game folder
keeps everything in the game folder.

Linux: 32-bit x86, gcc with 32-bit support, CMake 3.20+, Ninja and the 32-bit SDL3 (Debian/Ubuntu:
`gcc-multilib` and `libsdl3-dev:i386` after `dpkg --add-architecture i386`; Arch: `lib32-sdl3`
from `multilib`). The renderer is the OpenGL 3.3 driver module:

```
cmake -S . -B build-linux -G Ninja --toolchain tools/linux-i686.cmake -DCMAKE_BUILD_TYPE=Release \
      -DR2_USE_SDL=ON -DR2_SND_LINKED=ON -DR2_GLI_DX6=OFF -DR2_GLI_GL3=ON
cmake --build build-linux
```

Run `build-linux/Release/Rayman2` in the game folder, or package it:
`tools/linux/package.sh VERSION build-linux OUT deb appimage` makes the `.deb` (needs `dpkg-deb`)
and the AppImage (needs `appimagetool`, the i686 type2 runtime and an SDL3 that loads its backends
at run time; the script's header has the details). `.github/workflows/linux.yml` builds both in
Debian 13 on every push; `tools/linux/PKGBUILD` is the Arch package.

The original-toolchain build of upstream (byte matching) is described in
[BUILDING.md](BUILDING.md).

## Tools

| Command | Purpose |
|---|---|
| `python tools/run.py EXE --level Morb_00 --shot 10` | Run the game in a sandbox (your install is never written), load a level, take screenshots |
| `python tools/regress.py run EXE OUT` | Regression run: fixed input, per-frame state hashes |
| `python tools/regress.py diff A B` | Compare two regression runs |
| `python tools/build_ref.py --define ...` | Original-toolchain build with the fork's defines (reference) |
| `python tools/dc_tex_check.py DCDATA` | Check the Dreamcast texture decoder on every texture of your own disc's data folder |

## Documentation

- [docs/ROADMAP.md](docs/ROADMAP.md): milestones
- [docs/PLAN.md](docs/PLAN.md): the detailed plan, rules, measurements and open decisions
- [docs/DEVIATIONS.md](docs/DEVIATIONS.md): every departure from the original engine structure
- [docs/architecture.md](docs/architecture.md): engine structure, toolchain and link facts
- [BUILDING.md](BUILDING.md): the original-toolchain build and byte-matching tools (upstream)

## Credits

- [rayman2-pc-decomp](https://github.com/Torisutan/rayman2-pc-decomp): the decompilation this
  fork is built on.
- [Ray2Fix](https://github.com/spitfirex86/Ray2Fix) by Spitfire_x86 (MIT): the Hor+ formula and the
  full-width sprite rule of the widescreen support follow it.

## Legal

This repository contains no game data, executables or toolchain binaries. The prebuilt
`Rayman2.exe` and the Linux packages on the Releases page are compiled from this source (the exe
with the default options). They contain no game data, assets or original Ubisoft binaries, and
they run only with your own copy of the game (GOG release). Rayman is a trademark of Ubisoft. This
project is not affiliated with or endorsed by Ubisoft.
