# Roadmap

Milestones of this fork. The detailed plan, its rules and measurements are in [PLAN.md](PLAN.md);
this page is the overview. Milestone numbers are not release numbers: the last column names the
release that shipped a milestone or a large part of it ([CHANGELOG.md](../CHANGELOG.md)). Order can
change when measurements say so. Latest release: v0.6.3 (2026-12-11).

| Milestone | Content | Status | Released in |
|---|---|---|---|
| v0.1 | Modern Windows build, protection removed, DPI aware, widescreen | **done** | v0.1.0 - v0.1.2 |
| v0.2 | Cleanup and original bugs fixed | **done** (2026-12-25) | v0.1.1 - v0.2.0 |
| v0.3 | Solid codebase, portability inventory | **done** (2026-12-25; unreleased) | |
| v0.4 | Own sound drivers (no retail sound DLLs) | **done** (2026-12-24: part of the exe on every system; unreleased) | v0.5.0 (x64) |
| v0.5 | Platform layer and own renderer (no retail DLLs at all) | mostly done: SDL backends, OpenGL 3.3 renderer (standard since v0.4.0), Linux, 64-bit | v0.2.0 (Linux), v0.4.0, v0.5.0 (64-bit) |
| v0.6 | Frame rate decoupled from game logic | **done** (2026-12-09) | v0.6.0 |
| v1.0 | Windows (32- and 64-bit) and Linux | builds released; all play identically (2026-12-25) | v0.5.0 |
| cleanup | Code cleanup without new features: dead console and editor code, always-on options, DirectX 6 and the Windows sound backends; strict compiler warnings, one build description, the renderer switchable while the game runs | in progress (since 2026-12-21) | |
| later | macOS | in scope, postponed | |
| later | Advanced settings menu (now "Port Options"; replaces the website entry) | **done** (2026-11-29; its Dreamcast switch waits for the reading below) | v0.3.0 |
| later | Language screen only at the first start | **done** (2026-11-29) | v0.3.0 |
| later | Gamepad hotplug | **done** (2026-12-09) | v0.6.0 |
| later | Gamepad rumble | **done** (2026-12-09) | v0.6.0 |
| later | Homebrew ports (PSP, Wii U, the first Xbox) | open | |
| later | Vulkan renderer: GPU transform and lighting, physics for particles and debris, ray and path tracing | first step done (Vulkan driver module, 2026-12-09); GPU transform and lighting done (2026-12-11); rest planned (2026-12-07; physics 2026-12-09) | v0.6.0 (build option) |
| later | Reading the Dreamcast level files | inventory done (2026-11-29), loading open | |

How the finished milestones were reached: [history/PLAN_full.md](history/PLAN_full.md).

## Now: cleanup
No new features until it is done. Left: a speed comparison with the state before the cleanup, and
link-time optimisation if it gains anything. Then a release.

## v1.0: desktop platforms
Windows (32- and 64-bit) and Linux from one source. The regression run of the 32-bit Windows build is the
one reference for all of them. macOS is in scope but comes after v1.0.

## Later: Port Options menu
A clear structure for the options the fork has collected, with room for the lighting extras that are
only `ubi.ini` keys today.

## Later: Vulkan renderer
A second renderer beside the existing ones: transform and lighting on the GPU, then higher
fidelity up to ray and path tracing (x64, FSR); a render thread after ray tracing (2026-12-11:
it would save only about 0.2 ms a frame today). A GPU physics step simulates what is
only drawn: particles and debris that bounce and settle on the level, parts thrown off enemies
and objects; it never feeds the game logic, so the game plays exactly as before. The first step, a Vulkan driver of the
existing interface, is done (2026-12-09: CMake `R2_GLI_VK`, same picture as OpenGL); so is the
second, transform and lighting of the level's elements on the GPU with the same picture
(2026-12-11, test builds with the wide level loader); the rest
follows Phase 4, the x64 builds and v0.6. Plan: PLAN, "Vulkan renderer" (07.12.2026).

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
