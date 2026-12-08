# rayman2-pc-sdl

<a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

A portable engine for **Rayman 2: The Great Escape**, built from the decompiled PC source of
[rayman2-pc-decomp](https://github.com/Torisutan/rayman2-pc-decomp) (the retail `Rayman2.exe`,
GOG release, rebuilt byte for byte). This fork builds it with current compilers, removes the copy
protection, fixes the original engine's bugs, adds modern display and gamepad support, and runs on
Linux through SDL3. The original engine structure (modules, names, data structures, coding style)
is kept; every departure is listed in [docs/DEVIATIONS.md](docs/DEVIATIONS.md).

You need your own copy of the game. This repository contains no game data and no executables.

## Status (v0.4.0)

- Windows (32-bit, current MSVC) and Linux (32-bit x86, SDL3, OpenGL 3.3) play the whole game
  with the retail data.
- No copy protection; original crashes fixed; faster loading.
- Widescreen: Hor+ 3D and 4:3 UI at any resolution, HUD at the screen edges; DPI aware.
- Every change is measured with a regression harness (fixed input, engine state hashed every
  frame, compared against a baseline).

Details: [CHANGELOG.md](CHANGELOG.md). Next: [docs/ROADMAP.md](docs/ROADMAP.md).

## Install

Download from [Releases](https://github.com/Torisutan/rayman2-pc-sdl/releases).

- **Windows:** back up the game folder's `Rayman2.exe`, then copy the zip's contents
  (`Rayman2.exe`, `SDL3.dll`, `DLL/GliGL3vf.dll`) into the game folder. Needs the Visual C++
  2015-2022 x86 redistributable. The OpenGL 3.3 renderer is used while `DLL/GliGL3vf.dll` is
  there; delete it to go back to the install's renderer.
- **Linux:** the AppImage (any distribution; make it executable) or the `.deb` (Debian 13 /
  Ubuntu 26.04+), each as `x86_64` (64-bit) or `i686` (32-bit); Arch: `tools/linux/PKGBUILD`
  (the release) or `tools/linux/git/PKGBUILD` (the newest commit, `rayman2-pc-sdl-git`). The
  `i686` builds need the system's 32-bit OpenGL, window and audio libraries (Arch `lib32-sdl3`
  `lib32-mesa`, Debian/Ubuntu `libsdl3-0:i386` after `dpkg --add-architecture i386`). The first start asks for the installed game
  folder (the one with `Data/`) with a folder dialog and remembers it. Or, in a terminal:

  ```
  rayman2-pc-sdl --setup /path/to/Rayman2        # installed game folder (holds Data/)
  rayman2-pc-sdl --setup setup_rayman_2_*.exe    # or the GOG offline installer (needs innoextract)
  rayman2-pc-sdl                                 # play
  ```

  The game folder is only read. `RAYMAN2_GAME_DIR` overrides it.
- **RecompLauncher:** install it there and pick your installed game folder (the one with `Data/`)
  when it asks; it is only read and has to stay where it is. `ubi.ini`, options and saves stay
  in the launcher's data folder for the game (`recomplauncher.json`).

SDL builds (Linux, Windows SDL) keep `ubi.ini`, options and saves per user: Windows
`Documents\UbiSoft\Rayman 2`, Linux `$XDG_CONFIG_HOME` / `$XDG_DATA_HOME` under
`UbiSoft/Rayman 2`. A `portable.txt` in the game folder keeps them in the game folder.

Started from anywhere (SDL builds, Windows and Linux): `RAYMAN2_GAME_DIR` names the game folder,
and `RAYMAN2_USER_DIR` one folder for `ubi.ini`, options and saves, used even with
`portable.txt`. Without `RAYMAN2_GAME_DIR`, and outside a game folder, the game asks for the
installed game folder once with a folder dialog and remembers it (Windows
`%APPDATA%\rayman2-pc-sdl\gamedir`, Linux `~/.config/rayman2-pc-sdl/gamedir`, the file
`--setup` writes).

## Controls

Keyboard: as in the original game.

Gamepad (SDL builds; Xbox layout, other pads by position):

| Button | In game | In menus |
|---|---|---|
| Left stick, D-pad | move | select |
| A | jump, helicopter | confirm |
| B | | back |
| X | shoot (hold to charge) | |
| Y, or LB + RB | look (first person) | |
| LB / RB, right stick | camera left / right | list down / up |
| RT | strafe | |
| Start | menu | back (main menu) |

The Windows build without SDL uses DirectInput and the original game's pad bindings.

## Building

Windows: Visual Studio 2022+ with the C++ x86 tools, CMake 3.20+, Python 3, and Visual C++ 6.0
for `DINPUT.LIB` only. Create `local.json` in the repository root: `{ "vc6": "C:\\path\\to\\VC6" }`.

```
cmake -S . -B build-cmake -A Win32
cmake --build build-cmake --config Release
```

SDL3 build with the OpenGL 3.3 renderer (SDL3 from Visual Studio's vcpkg, manifest mode):

```
cmake -S . -B build-gl -A Win32 -DR2_USE_SDL=ON -DR2_GLI_GL3=ON -DVCPKG_TARGET_TRIPLET=x86-windows ^
      -DCMAKE_TOOLCHAIN_FILE="%VCINSTALLDIR%vcpkg\scripts\buildsystems\vcpkg.cmake"
cmake --build build-gl --config Release
```

Copy the exe (and, for the SDL build, `SDL3.dll` and `DLL/GliGL3vf.dll`) into the game folder;
`GLI_DllFile=GliGL3` in `ubi.ini` selects the OpenGL renderer.

Linux: gcc with 32-bit support, CMake, Ninja, 32-bit SDL3 (Debian/Ubuntu `gcc-multilib`
`libsdl3-dev:i386`; Arch `lib32-sdl3`).

```
cmake -S . -B build-linux -G Ninja --toolchain tools/linux-i686.cmake -DCMAKE_BUILD_TYPE=Release \
      -DR2_USE_SDL=ON -DR2_SND_LINKED=ON -DR2_GLI_DX6=OFF -DR2_GLI_GL3=ON
cmake --build build-linux
tools/linux/package.sh VERSION build-linux OUT deb appimage   # optional packages
```

CMake options (default in brackets):

| Option | Effect |
|---|---|
| `R2_NO_PROTECTION` [on] | copy protection excluded |
| `R2_FIX_BUGS` [on] | original crashes and undefined behaviour fixed ([docs/BUGS.md](docs/BUGS.md)) |
| `R2_WIDESCREEN` [on] | Hor+ 3D view and 4:3 UI at wide resolutions |
| `R2_HIGH_RESOLUTION` [on] | display modes beyond the original's |
| `R2_FAST_LOADING` [on] | loading screen refreshed at a bounded rate |
| `R2_LOCAL_UBIINI` [on] | `ubi.ini` from the game folder |
| `R2_USER_FOLDER` [on] | settings and saves per user (SDL builds) |
| `R2_LANGUAGE_ONCE` [on] | language screen only until a language was chosen |
| `R2_ADVANCED_SETTINGS` [on] | "Advanced Settings" page in place of the website entry |
| `R2_PERFORMANCE` [on] | less work per frame for slow machines (OpenGL renderer: batched draws), same picture |
| `R2_REGRESS` [on] | regression harness, inactive unless started by `tools/regress.py` |
| `R2_GLI_DX6` [on] | Direct3D 6 renderer built into the exe |
| `R2_USE_SDL` [off] | window, input, timers and sound output through SDL3 |
| `R2_GLI_GL3` [off] | OpenGL 3.3 renderer module (needs `R2_USE_SDL`) |
| `R2_SND_LINKED` [off] | sound drivers linked into the exe |
| `R2_HIGH_FRAMERATE` [off] | game logic at a fixed 60 Hz step (work in progress) |
| `R2_DREAMCAST_LEVELS` [off] | read the Dreamcast levels (work in progress) |
| `R2_PROFILER` [off] | profiler zones sent to [Tracy](https://github.com/wolfpld/tracy) (`R2_TRACY_DIR`: its source tree, the profiler's version) |

The original-toolchain build (byte matching) is upstream's: [BUILDING.md](BUILDING.md).

## Tools

| Command | Purpose |
|---|---|
| `python tools/run.py EXE --level Morb_00 --shot 10` | run in a sandbox (the install is never written), load a level, take screenshots |
| `python tools/regress.py run EXE OUT` / `diff A B` | regression run and comparison |
| `python tools/build_ref.py --define ...` | original-toolchain build with the fork's defines |

## Documentation

[docs/ROADMAP.md](docs/ROADMAP.md) milestones · [docs/PLAN.md](docs/PLAN.md) plan, rules,
measurements · [docs/DEVIATIONS.md](docs/DEVIATIONS.md) departures from the original structure ·
[docs/architecture.md](docs/architecture.md) engine structure · [BUILDING.md](BUILDING.md) upstream
build

## Credits

- [rayman2-pc-decomp](https://github.com/Torisutan/rayman2-pc-decomp): the decompilation this fork
  is built on.
- [Ray2Fix](https://github.com/spitfirex86/Ray2Fix) by Spitfire_x86 (MIT): the Hor+ formula and the
  full-width sprite rule of the widescreen support.

## Legal

The prebuilt binaries on the Releases page are compiled from this source. They contain no game
data, assets or original Ubisoft binaries and run only with your own copy of the game (GOG
release). Rayman is a trademark of Ubisoft. This project is not affiliated with or endorsed by
Ubisoft.
