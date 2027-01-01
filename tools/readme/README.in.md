# rayman2-pc-sdl

<a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

A portable engine for **Rayman 2: The Great Escape** on Windows and Linux, 32- and 64-bit. It has no
copy protection, fixes the original engine's bugs, and adds widescreen, high frame rates, gamepad
support and OpenGL, Vulkan and (macOS) Metal renderers.

It grew out of [rayman2-pc-decomp](https://github.com/Torisutan/rayman2-pc-decomp), the finished
decompilation of the retail `Rayman2.exe` (GOG release), and has been a project of its own since
December 2026: it no longer follows the decompilation or matches the retail bytes. The original
engine structure (modules, names, data structures, coding style) is kept; every departure is
listed in [docs/DEVIATIONS.md](docs/DEVIATIONS.md).

You need your own copy of the game. This repository contains no game data and no executables.

## Built on this engine

- **[Rayman 2 Online](https://github.com/GianniGr/rayman2-online)**: co-op for up to four players on Windows, by GianniGr
- **[Rayman 2 PS4](https://github.com/SoftwareRat/rayman2-ps4)**: native PlayStation 4 port, by SoftwareRat; part of this repository, too: [docs/PS4.md](docs/PS4.md)

## Status

{{status}}

Every change is measured with a regression harness (fixed input, engine state hashed every frame,
compared against a baseline).

Details: [CHANGELOG.md](CHANGELOG.md). Next: [docs/ROADMAP.md](docs/ROADMAP.md).

## Original and Modern graphics

The original look is the default. Modern, a second renderer for 64-bit with Vulkan or Metal (Port Options,
Modern graphics), adds light from what glows, soft shadows and shining metal; grass, surface depth and a smoother
or dark Rayman can be switched on beside it. Left Original, right Modern with them:

| | |
|---|---|
| ![Grass grows around the portal in the Glade](docs/images/modern_grass.jpg) | ![A laser beam lights the tunnel around it](docs/images/modern_laser.jpg) |
| ![Rayman with a round nose, head and hands](docs/images/modern_skin.jpg) | ![Red beams light the wall and the floor](docs/images/modern_beams.jpg) |
| ![The planks of a bridge stand out](docs/images/modern_planks.jpg) | ![A lamp shines back from the robot's metal](docs/images/modern_metal.jpg) |
| ![A portal's light falls on the stones](docs/images/modern_portal.jpg) | ![Shadows in the grass](docs/images/modern_shadows.jpg) |
| ![Dark Rayman's eyes glow](docs/images/modern_dark.jpg) | ![Ly with a rounder head, in the grass](docs/images/modern_friends.jpg) |
| ![Ly rides the walking shell in Rayman's place](docs/images/modern_ly.jpg) | |

## Install

Latest release: **[v{{version}}](https://github.com/Torisutan/rayman2-pc-sdl/releases/tag/v{{version}})**
({{date}}): {{summary}} Older ones: [Releases](https://github.com/Torisutan/rayman2-pc-sdl/releases).

{{downloads}}

On a 64-bit system take the 64-bit file: it needs no 32-bit libraries.

- **Windows:** back up the game folder's `Rayman2.exe`, then copy the zip's contents
  (`Rayman2.exe`, `SDL3.dll`; up to v0.6.3 also `DLL/GliGL3vf.dll`) into the game folder. Needs the Visual C++
  2015-2022 redistributable (x64 for `win64`, x86 for `win32`). The renderers
  are part of the exe.
- **macOS** (11 or newer, Intel and Apple silicon): open the `.dmg` and drag the app into Applications. It is not registered with
  Apple, so macOS refuses the first start: then System Settings, Privacy & Security, Open Anyway (macOS 14 and older: right-click,
  Open). The first start asks for the installed game folder; the GOG installer needs Windows, so copy the folder from there. Checked
  on an Intel Mac; on Apple silicon only that it starts.
- **Renderer:** OpenGL 3.3 (default) or Vulkan 1.3, on macOS Metal: Port Options, Graphics.
- **Linux:** the AppImage (any distribution; make it executable), the tarball (the AppImage's
  folder, start its `AppRun`) or the `.deb`; Arch: `tools/linux/PKGBUILD` (the release) or
  `tools/linux/git/PKGBUILD` (the newest commit, `rayman2-pc-sdl-git`). The `i686` builds need
  the system's 32-bit OpenGL, window and audio libraries (Arch `lib32-sdl3` `lib32-mesa`,
  Debian/Ubuntu `libsdl3-0:i386` after `dpkg --add-architecture i386`). The first start asks for
  the installed game folder (the one with `Data/`) with a folder dialog and remembers it. Or, in a
  terminal:

  ```
  rayman2-pc-sdl --setup /path/to/Rayman2        # installed game folder (holds Data/)
  rayman2-pc-sdl --setup setup_rayman_2_*.exe    # or the GOG offline installer (needs innoextract)
  rayman2-pc-sdl                                 # play
  ```

  The game folder is only read. `RAYMAN2_GAME_DIR` overrides it.
- **RecompLauncher:** install it there and pick your installed game folder (the one with `Data/`)
  when it asks; it is only read and has to stay where it is. The launcher picks the right file
  for the system. `ubi.ini`, options and saves stay in the launcher's data folder for the game
  (`recomplauncher.json`).

The game keeps `ubi.ini`, options and saves per user: Windows
`Documents\UbiSoft\Rayman 2`, Linux `$XDG_CONFIG_HOME` / `$XDG_DATA_HOME` under
`UbiSoft/Rayman 2`, macOS `~/Library/Application Support/UbiSoft/Rayman 2`. A `portable.txt` in the game folder keeps them in the game folder.

Started from anywhere: `RAYMAN2_GAME_DIR` names the game folder,
and `RAYMAN2_USER_DIR` one folder for `ubi.ini`, options and saves, used even with
`portable.txt`. Without `RAYMAN2_GAME_DIR`, and outside a game folder, the game asks for the
installed game folder once with a folder dialog and remembers it (Windows
`%APPDATA%\rayman2-pc-sdl\gamedir`, Linux `~/.config/rayman2-pc-sdl/gamedir`, the file
`--setup` writes).

## Controls

Keyboard: as in the original game, and F2 to switch between the original look and your own settings. Options, Control, Keyboard changes the keys to jump, shoot, look, turn the camera and strafe, and that of F2: choose a line and press the new key. A key another of these has changes places with it; keys the game needs elsewhere (the arrows, Enter, the second key of an action) are passed over, and Esc leaves the line as it was. Alt+Enter: fullscreen or a window.

Gamepad (Xbox layout, other pads by position):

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
| RS (click) | original look / your own (F2) | the same |

## Options

**Port Options** in the main menu:

- **Display**: High FPS, VSync, FPS limit, Interpolation, Widescreen, Fullscreen (off: a window; Alt+Enter changes it, too), and the page Rounder shapes (64-bit) with Smooth NPCs (everyone but Rayman and the robots rounder) and 3D objects (plums, cannon balls, bombs and machine joints are round instead of flat pictures)
- **Graphics**: renderer (OpenGL, Vulkan; macOS: Metal), HD textures (a pack of your own as `Data/TexturesHD.cnt`, none comes with the game), anisotropy (texture filtering), render scale, anti-aliasing, grass and surface depth (with Modern graphics on)
- **Skin select** (64-bit): the character, then its skin, on a screen of their own with the character beside the list: up and down, Enter to choose, Esc for a step back. Rayman has the original, smooth (rounder), dark and dark smooth, and the skin files in `Skins` beside ubi.ini (`tools/skin_pack.py` makes one from pictures); Ly has her own moves and voice and needs no file
- **Modern graphics** (a new renderer in the making: 64-bit, Vulkan or Metal): on or off, quality (low to ultra: the settings here and in Graphics at once), shadows, glow light, bloom, water (detail: off, low or medium; reflections), TAA (smooth edges from several pictures, while anti-aliasing is off)
- Footprints (in sand and mud, with Modern graphics on), Rumble
- **Dreamcast levels**: the Dreamcast version's levels, with saves of their own. Copy the folder `DCDATA` from your own Dreamcast disc into the game folder, switch it on and start the game again

F2 or a click of the right stick during play shows the original look (Modern graphics, HD textures, anisotropy, render scale, anti-aliasing, skin, Smooth NPCs and 3D objects) and, pressed again, your own settings. They are kept meanwhile. Options, Control changes the key (Keyboard) and the gamepad's button (Gamepad buttons, Next), or turns the button off.

Entries the renderer or the graphics card cannot do are greyed out. The Graphics options and Modern graphics are off by default.

What each option does: [CHANGELOG.md](CHANGELOG.md), v0.7.0.

## Building

Windows: Visual Studio 2022 or newer with the C++ tools and vcpkg, and Python 3. In a "Developer
PowerShell for VS":

```
cmake --preset windows-x64
cmake --build --preset windows-x64
```

Linux: gcc or clang, CMake, Ninja, Python 3 and SDL3 (Debian/Ubuntu `libsdl3-dev`, Arch `sdl3`):

```
cmake --preset linux
cmake --build --preset linux
```

macOS: Apple's command line tools, CMake, Ninja, SDL3, `glslc` and `spirv-cross`:

```
cmake --preset macos -DR2_GLI_MTL=ON
cmake --build --preset macos
```

`windows-x86` and `linux-i686` are the 32-bit builds. The program is in `build/PRESET/Release`; on
Windows copy it and `SDL3.dll` into the game folder. More: [BUILDING.md](BUILDING.md).

CMake options (default in brackets):

{{options}}

## Tools

| Command | Purpose |
|---|---|
| `python tools/run.py EXE --level Morb_00 --shot 10` | run in a sandbox (the install is never written), load a level, take screenshots |
| `python tools/regress.py run EXE OUT` / `diff A B` | regression run and comparison |
| `python3 tools/smooth_check.py` | check the rounder body parts and the skin files (GLI/GLI_smooth.c, GLI/GLI_skins.c, GLI/GLI_skinfile.c, GLI/GLI_skinbody.c, GLI/GLI_levelfile.c, HIE/HieSkin.c) without the game, and with its folder as argument Ly; needs SDL3 and pkg-config |
| `python3 tools/skin_screen_check.py` | check the select screen's keys, gamepad buttons and lists, the gamepad's button of F2 and the keyboard's keys (GAM/GAM_skinscreen.c, GAM/GAM_characters.c, IPT/Specif/sdl_ipt.c) without the game; needs SDL3 and pkg-config |
| `python3 tools/look_check.py` | check the key between the original look and the player's settings (GAM/GAM_advset.c, GAM/GAM_look.c) without the game; needs SDL3 and pkg-config |
| `python3 tools/list_check.py` | check the list see-through triangles are sorted in (`GliShared/src/clip`) without the game: long rows, their order, a full list; builds `tools/list_check/check.c`; macOS or Linux, needs cc and SDL3 |
| `python3 tools/window_check.py` | check the change between fullscreen and a window (`GliShared/src/device`) without the game and without a screen; macOS or Linux, needs cc and SDL3's headers |

## Documentation

[docs/ROADMAP.md](docs/ROADMAP.md) milestones · [docs/PLAN.md](docs/PLAN.md) plan, rules,
measurements · [docs/DEVIATIONS.md](docs/DEVIATIONS.md) departures from the original structure ·
[docs/architecture.md](docs/architecture.md) engine structure · [BUILDING.md](BUILDING.md)

## Credits

- [rayman2-pc-decomp](https://github.com/Torisutan/rayman2-pc-decomp): the decompilation this engine
  started from.
- [Ray2Fix](https://github.com/spitfirex86/Ray2Fix) by Spitfire_x86 (MIT): the Hor+ formula and the
  full-width sprite rule of the widescreen support.
- [FidelityFX Super Resolution 1](https://github.com/GPUOpen-Effects/FidelityFX-FSR) (MIT, copyright (c) 2021
  Advanced Micro Devices, Inc.): the enlarging along edges in Modern graphics; its licence is in
  [GLM_Enlarge.frag](GliModern/shaders/GLM_Enlarge.frag).

## Legal

The prebuilt binaries on the Releases page are compiled from this source. They contain no game
data, assets or original Ubisoft binaries and run only with your own copy of the game (GOG
release). Rayman is a trademark of Ubisoft. This project is not affiliated with or endorsed by
Ubisoft.
