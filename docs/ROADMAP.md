# Roadmap

Milestones of this fork. The detailed plan, its rules and measurements are in [PLAN.md](PLAN.md);
this page is the overview. Milestone numbers are not release numbers: the last column names the
release that shipped a milestone or a large part of it ([CHANGELOG.md](../CHANGELOG.md)). Order can
change when measurements say so. Latest release: v0.7.2 (2026-12-25).

| Milestone | Content | Status | Released in |
|---|---|---|---|
| v0.1 | Modern Windows build, protection removed, DPI aware, widescreen | **done** | v0.1.0 - v0.1.2 |
| v0.2 | Cleanup and original bugs fixed | **done** (2026-12-25) | v0.1.1 - v0.2.0 |
| v0.3 | Solid codebase, portability inventory | **done** (2026-12-25) | v0.7.0 |
| v0.4 | Own sound drivers (no retail sound DLLs) | **done** (2026-12-24: part of the exe on every system) | v0.5.0 (x64), v0.7.0 |
| v0.5 | Platform layer and own renderer (no retail DLLs at all) | mostly done: SDL backends, OpenGL 3.3 renderer (standard since v0.4.0), Linux, 64-bit | v0.2.0 (Linux), v0.4.0, v0.5.0 (64-bit) |
| v0.6 | Frame rate decoupled from game logic | **done** (2026-12-09) | v0.6.0 |
| v1.0 | Windows (32- and 64-bit) and Linux | builds released; all play identically (2026-12-25) | v0.5.0, v0.7.0 |
| cleanup | Code cleanup without new features: dead console and editor code, always-on options, DirectX 6 and the Windows sound backends; strict compiler warnings, one build description, the renderer switchable while the game runs | **done** (2026-12-25) | v0.7.0 |
| later | macOS | in scope, postponed | |
| later | Advanced settings menu (now "Port Options"; replaces the website entry) | **done** (2026-11-29; its Dreamcast switch waits for the reading below) | v0.3.0 |
| later | Port Options in pages: display, graphics, lighting, effects; with the renderer, Moving lights and Bloom | **done** (2026-12-25) | next release |
| later | Loading without stutter | open, next | |
| later | Language screen only at the first start | **done** (2026-11-29) | v0.3.0 |
| later | Gamepad hotplug | **done** (2026-12-09) | v0.6.0 |
| later | Gamepad rumble | **done** (2026-12-09) | v0.6.0 |
| later | Homebrew ports (PSP, Wii U, the first Xbox) | open | |
| later | Vulkan renderer: GPU transform and lighting, physics for particles and debris, ray and path tracing | renderer, transform and lighting on the GPU, and ray-traced shadows, ambient occlusion and global illumination done (2026-12-25); physics and path tracing open | v0.7.0 |
| later | Reading the Dreamcast level files | inventory done (2026-11-29), loading open | |

How the finished milestones were reached: [history/PLAN_full.md](history/PLAN_full.md).

## v1.0: desktop platforms
Windows (32- and 64-bit) and Linux from one source. The regression run of the 32-bit Windows build is the
one reference for all of them. macOS is in scope but comes after v1.0.

## Next: loading without stutter
On slow machines the picture stops while something loads. Goal: loading never holds up the picture, either
in the background or decoupled from showing it. Fast machines hide the problem, so it starts with a
test that slows down file reads and logs every late frame with what was loading; what moves to the
background follows from that. The game logic waits exactly where it waits today, so it plays the same.

## Later: Vulkan renderer
A second renderer beside the existing ones: transform and lighting on the GPU, then higher
fidelity up to ray and path tracing (x64, FSR); a render thread after ray tracing (2026-12-11:
it would save only about 0.2 ms a frame today). A GPU physics step simulates what is
only drawn: particles and debris that bounce and settle on the level, parts thrown off enemies
and objects; it never feeds the game logic, so the game plays exactly as before. The first step, a Vulkan driver of the
existing interface, is done (2026-12-09: CMake `R2_GLI_VK`, same picture as OpenGL); so are transform and
lighting of the level's elements on the GPU (64-bit builds) and ray-traced shadows, ambient occlusion and
global illumination (v0.7.0). Open: PLAN, "Vulkan renderer".

## Later: Dreamcast level files
The engine reads the PC release's level files. Goal: also load the levels of the Dreamcast
release, beside the PC ones. Inventory first: which files and structures differ from the PC
format (container, relocation, textures, sound banks), and whether each difference is read at
load time or converted offline. Nothing about the format is assumed until measured.

## Later: homebrew ports
PSP and the first Xbox (memory budget to measure first), and Wii U (big-endian data: swap at load
time or convert offline).

## Open decisions
- Big-endian data: swap at load time or convert offline.
- License: none so far, as the decompilation.
