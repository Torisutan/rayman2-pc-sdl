# rayman2-pc-sdl: plan

This fork turns the finished byte-matching decompilation
([rayman2-pc-decomp](https://github.com/Torisutan/rayman2-pc-decomp)) into a portable, maintainable
game engine: Windows and Linux today; macOS, PSP, Wii U and the first Xbox later. You need your own
copy of the game data. None is included.

This page says what holds today: the rules, how each part is built, and what is open. How it got there,
step by step with every measurement, is in [history/PLAN_full.md](history/PLAN_full.md) (until
25.12.2026); code comments that name a step (V1c, L1, 4.3c3, "Phase 5 step 8", ...) mean the section of
that file with the same title. Milestones: [ROADMAP.md](ROADMAP.md).

## Rules

1. **Keep the original engine structure:** the module split (`GAM`, `GLI`, `SND`, `MMG`, ...), the
   function and global names, the file layout and the data structures. Deviate only when there is no
   other way, with a comment at the place and a row in [DEVIATIONS.md](DEVIATIONS.md).
2. **The fork goes its own way.** The decompilation is finished and no longer merged (24.12.2026); the
   last common state is the tag `pre-cleanup`. The code need not match the retail bytes any more.
3. **One concern per commit.** A bug fix carries `FIX(BUGS.md#n)` and a row in [BUGS.md](BUGS.md).
4. **Measure before and after.** The regression run stays identical, except where a change intends a
   difference; then the commit says which.
5. **Write in the original engine's style:** names (module prefix, `ul`, `p_st`, `fn_v`, ...), `/* */`
   comments, `#endif /* NAME */`.
6. **The game plays as the original.** Everything the fork adds can be switched off in Port Options or
   `ubi.ini`.

## Platform macros

The code compiles for every target with few switches; what a target lacks is supplied by a file of
its own, not by conditions in the engine.

| Macro | Set | Meaning |
|---|---|---|
| `WIN32`, `LINUX`, `OSX` | by target | Windows, Linux, macOS. The code asks for `WIN32`, everything else is its `#else`; `OSX` only where macOS differs from Linux |
| `PS4` | PlayStation 4 (`docs/PS4.md`) | beside `LINUX`: the console's own calls instead of SDL's (`Rayman2.exe/src/PS4/`) |
| `WIN64` | 64-bit Windows | beside `WIN32` |
| `WIDE_POINTERS` | 64-bit targets | the original's data or allocator units hold a pointer |
| `RAYMAN2_WIDE_LEVELS` | 64-bit always; 32-bit option | "64-bit data", below |
| `RAYMAN2_DREAMCAST_LEVELS` | option | "Dreamcast loading", below |
| `USE_GLI_VK` | option | the Vulkan driver beside the OpenGL one |
| `USE_GLI_MTL` | option, macOS | the Metal driver beside the OpenGL one |
| `RAYMAN2_MODERN` | 64-bit with Vulkan or Metal | "Modern renderer", below |
| `USE_PROFILER` | option | "Performance", below |
| `RAYMAN2_REGRESS` | option, on | the regression harness; does nothing while no scenario is set |

A console adds its target macro and `GAMECONSOLE`, the original's name for the group.

**Platform glue.** Shared code calls names the module owns, never a system API, and no name of a system
API is redefined. What differs by system lives in `GAM/Specif/PC_System.c` and `LNX_System.c` (Linux and
macOS) behind `GAM/GAM_system.h`; what SDL gives is called directly from the module's `sdl_*.c`. The
headers `LDR/Specif/u_types.h`, `u_files.h` and `u_script.h` declare the types and C runtime functions
the engine expects, on every system with the behaviour of the Microsoft C runtime (file names without
regard to case, `rand`, `sprintf`, `qsort`).

**Backend library:** SDL3 on Windows, Linux, macOS and PSP; SDL2 on Wii U.

## Arithmetic

The original was compiled for the x87, which keeps intermediate results wider than `float`. Where the game
depends on it, the C computes in `double` and rounds where the original stored. One recording of the
32-bit Windows build is the reference for every target: the game state of all 75 parts (menu, scenarios,
70 levels) is the same on each. Only the number of draw calls differs, by design, between the loaders.

## 64-bit data

The level files hold 32-bit pointers and the structures of a 32-bit program. Widened at load
(decided 01.12.2026): `MMG/SNA_wide.c` reads the file and its relocation tables, and one loader per kind
of structure, in the module that owns it (`*/Specif/Wide*.c`), builds the native object field by field,
as the original's console versions load theirs. Always used on 64-bit targets. On 32-bit x86 an option;
the 32-bit form stays because PSP, Wii U and the first Xbox need the original's loader.
Inventory of what depends on size and byte order: [history/PORTABILITY.md](history/PORTABILITY.md) (20.12.2026).

## Display

- **Widescreen:** the 3D view widens (Hor+), the 2D keeps its 4:3 layout in the centre, the in-game
  counters move to the corners of the screen.
- **High resolutions**, borderless full screen, and a loading screen that waits for the display at most
  every 100 ms.
- **Display: frame rate decoupled from game logic:** the logic runs in steps of 1/60 s, the picture at
  the display's rate. Between two steps the drawn positions, the camera and the animations are blended;
  the logic never sees the blended values.

## Performance

Rule: the same picture and the same game with less work per frame. `USE_PROFILER` builds send the
original's `PRF` chronos to the Tracy profiler. Run-time speed decides open questions of form.

The loops over an object's points and the matrix product are in `MTH/Specif/PC_Vector.c`, in C, SSE2 and AVX2, chosen
at the start by what the processor has. A new form must give the bits of the original's loop:
`tools/mth_vector_check` compares them (a minute, no game). Other targets use the C form or add their own.

## OpenGL driver

`GliGL3vf.dll/`, OpenGL 3.3 core, linked into the program: the standard renderer, close to the original's
Direct3D 6 picture. What both drivers use is in `GliShared/`. The shaders are files, compiled into the
driver.

## Vulkan renderer

`GliVKvf.dll/`, Vulkan 1.3, built in with `R2_GLI_VK`. Done: the same picture as OpenGL (VK0), transform
and lighting on the GPU with the original's formulas (VK1), anisotropy, anti-aliasing and render scale (VK3).
Both renderers draw the original's look and nothing else (28.12.2026). Open: the modern renderer below, physics
of drawn particles and debris (VKP), a render thread (VK2: it would save about 0.2 ms a frame).

**Changing the renderer while the game runs:** a table of entry points per driver
(`GLI/Specif/GLI_Drivers.c`); the game closes the old one, replaces the window, starts the new one and
uploads the textures again.

## Metal renderer

macOS only, `GliMTLvf.dll/`, built in with `R2_GLI_MTL` (`GLI_DllFile=GliMTL`), in the Vulkan driver's form, in
Objective-C. The aim is the original's look, the same picture as OpenGL, on every Mac with Metal 2. Done: the whole
picture, with transform and lighting on the GPU (`mtl_hw.m`, as `vk_hw.c`); anisotropy, render scale and anti-aliasing
as the Vulkan driver's (a sample count the card lacks becomes the next higher one it has); the Graphics page of Port
Options, with Metal where other builds have Vulkan. The shaders are the Vulkan driver's, translated when the game is
built (`glslc`, `spirv-cross`) and compiled when the renderer starts, so a build needs no Xcode. OpenGL stays the
default. A frame on an Intel Iris Pro (1680 x 1050, three levels) takes 3.2 to 3.7 ms with Metal and 3.2 to 3.6 with
OpenGL, both held up by the card; of the processor 1.0 to 1.1 ms against 1.2 to 1.4.

## Modern renderer

A second path beside the original one, 64-bit with Vulkan or Metal only, never mixed into it: its own scene feed, frame,
lights, shadows, materials and image. The extras once built onto the original path (per-pixel lighting, scenery and
moving lights, shadows, ambient occlusion, global illumination, HDR, bloom) were removed from it on 28.12.2026; the
tag `pre-original` has them, with the measured lum colours and the test for fill lights, which the new path can use.
A path traced renderer comes after it.

**Where it lives.** Two parts. What reads the engine is in the engine, beside the draw it follows: the scene feed
`SCT/SctScene.c`. The renderer is a module of its own, `GliModern/`, linked into 64-bit builds with Vulkan
or Metal (`RAYMAN2_MODERN`). It is no third driver: it uses the driver's device, uploads, elements and textures, because
the driver draws the HUD and the menus on top in the same frame. What it asks of the card goes through one header,
`GLM_dev.h`: `GLM_devVK.c` answers with Vulkan, `GLM_devMTL.m` with Metal: the same picture, and every setting of
it can be changed during play. The shaders are translated as the Metal driver's are. On an Intel Iris Pro (1680 x 1050) a
frame takes 4.8 ms in Learn_10 and 7.6 in Boat01, where the original's look takes 3.3 and 2.5.

**The scene feed.** Before the sectors are sent, a list of every object the draw could send, seen or not: the
superobject as its stable id, the level of detail, the matrix it is drawn with (between two steps with High FPS) and
the driver's elements. With each come its matrix, shape and the camera of the previous draw, or the mark that there is
none (first seen, another object, a jump, a camera cut, a restarted clock). Each element of triangles has its material
as a value (`GLI/MatScene.c`): the texture its animation shows now, scrolling, colours, transparency with the actor's
distance fade, blending, culling side. The lights of the active sectors are in the scene once each; each object has the
ones the original gives it and the colours its points start from, each sector its fog and far plane. Sprites are
rectangles in the world: the objects' come with the walk, the particles and the sky from the draw, which moves them only
then. Lens flares are left out (no level shows one). The feed walks as the original's draw does, without the culling,
and never writes to the engine. On with the renderer. `R2_SCENE_REPORT=FILE` in the environment
turns it on without it and checks it: whatever the draw sends is looked up in the feed, one line per level and 50 draws.

**The frame.** Built so far, on with Port Options "Modern graphics" (`ModernGraphics` in `ubi.ini`; `R2_MODERN=1` or `0` in the
environment goes first): the hand-over and the triangles
(`GLM_scene.c`) with their textures, start colours, fog, morphs and the wave effect, drawn into the module's own image; the sky after the solid ones, where nothing covers it; then the see-through ones with the sprites, particles and
tints, sorted one by one as the original's list and drawn at once. The objects' lights are the original's formulas, summed per pixel, all in
camera space; three differences are meant. Where the original cuts a triangle at the view's edges it mixes the colours in
whole steps and loses up to 7 of 255 at every cut, so large see-through surfaces come out darker and thinner (Ball,
Whale_05); this renderer's are exact. And the original lights a mirrored part (a left hand made from the right one) with
a parallel light from the mirrored direction, this renderer from the light's. And fog starts and ends at its distance, not at
the next corner (30.12.2026; `R2_FOG=0` in the environment: at the corners): it is even along the depth, so each pixel only
limits it. Seen where triangles are large: the sky of Ile_10, the water of Nave_15, up to 9 of 255 in a picture's mean;
nothing measurable in time. The pause menu's background is the
driver's, drawn before the hand-over and copied under the world. The passes are a fixed list (`GLM_pass.c`): that copy
where there is one, the scene, the output into the driver's target. The game still walks and sends the main view as always, so its state and
the animations' clocks stay the same; the Vulkan driver only withholds those draws. When the world is complete (sectors,
particles, sky, the pause menu's background, which lies behind the world; `fn_vDisplayAll`, before the counters) the driver
ends its rendering, the module draws the scene and then its finished picture into the view's clip window (the cinema bars
are what lies outside it), and the driver goes on in the same command buffer with HUD, menus and full screen tints. The
driver's rendering starts with its first draw and keeps the clear and the bars until then, so the module's pass usually
comes first and clears the target itself: ending a pass and going on with it cost an Intel UHD 0.3 ms a frame.
- Passes in one fixed list with the images each reads and writes; the barriers come from that list. No general graph
  compiler: about ten passes are planned. `R2_VK_PASSTIMES=FILE` in the environment writes each pass's time.
- The scene's image holds the colours as the screen shows them, and the see-through surfaces are mixed in them: rain,
  water, fire and glows are made for the original's mixing. Mixed in linear light (tried 29.12.2026) rain became thick
  bars, water hid what is under it and fire lost its yellow. New light is added up linear in the shaders and turned back
  before it is written; a pass that needs linear values, such as bloom, converts when it reads.
- The format is a packed 32-bit float, so values above white are kept: full screen memory traffic is what a slow graphics chip pays for (an
  almost empty 1080p frame costs an MX130 0.73 ms), and 16-bit float costs it 0.35 ms more, an Intel UHD 0.15. Depth 32-bit float (the original's are 8 and 16 bits, and stay the driver's own). Its colour steps
  (blue 5 bits a power of two) are not visible, on average a quarter of 1 in 255 off; noise over them did not help.
- Textures in one array indexed by the material. Objects, materials and lights in buffers written once a frame, so a
  draw binds only its element's vertices. Objects outside the clip window are left out by their bounding sphere, the
  rest drawn front to back, those with holes in their texture after the others.
- The scenery keeps its start colours, the level's light stored per point; moving lights light it per pixel. Summing the map's lights per
  pixel in place of the stored colours was tried (29.12.2026): they are placed for the points, so between them hard circles and black patches
  show, and a frame of Learn_30 cost an MX130 122 ms instead of 1.5. So a pixel has few lights, and no clusters are needed.
- No depth pass before the scene (tried 29.12.2026): the solid objects are drawn front to back and a pixel is cheap, so it made most
  frames up to 0.09 ms slower on an MX130 and an Intel UHD.
- Shadows (`GLM_shadow.c`; in the environment `R2_SHADOW_MAP` 0: none, 1: shows the map; `R2_SHADOW_MAX`: fewer): 32 tiles of 256 pixels in one
  2048 x 1024 depth image, given to the played actor and then to the largest on the screen. An actor has a tile for each of the four strongest lamps
  that shine down on it steeply enough (its sector's map, moving ones), filled by its bounding sphere as the lamp sees it, and one from above
  for what they are short of 0.62 of the light. A lamp's shadow is 1.3 times as dark as its share, at most 0.8: with the true share it was hardly seen (31.12.2026). Most map lights are painting ones (lit by distance alone); their place gives the direction. The scenery and
  other actors lose the lamp's share AT THE ACTOR, one number a shadow: a share per point brought hard edges (the trial with the lamps per pixel).
  Every share goes to 0 before its lamp or actor is left out, so nothing jumps and no frame needs the one before (a light turned from lamp to lamp
  over time went infinitely far on its way to "above", and the tile's floats lost the actor). A shadow fades out over six radii, for no
  scenery stops it yet, and falls only on sides that face the light. It is drawn over the finished opaque triangles: those it may reach once more, at
  the same depth, inside its rectangle of the screen, the picture times what is left. Asked in the scene's own shader instead, every pixel paid
  for it: 3.5 ms more on an MX130 with the shadows in a storage buffer, 1.0 in a uniform buffer; now 0.2 to 0.8 (Intel UHD 0.4 to 1.0), with
  nearly all its arithmetic at the corners. The edge is soft, wider the farther behind the actor: four compared samples in tiles of 256
  cost what one in 512 did. The original's round shadow is not in the feed: Modern never draws it.
  Only solid parts throw one. Whale_05 has beams of light and sheets that are actors up to 160 units wide: nothing of them is in the map, but five empty
  shadows went over the whole screen, 40 % of the scene's time on the Intel UHD (30.12.2026).
- The scenery throws no shadow on the actors (measured 29.12.2026, the first 300 frames of 70 levels, the world's collision geometry): walls stand between an actor and
  most of the light the original gives it, for half of the played ones 84 % or more. It shines through them on purpose; with real shade they would be nearly black.
  Of the levels where the played actor has a shadow lamp (27), the lamp is mostly behind a wall in 5; it lights the floor there all the same, so
  the shadow's direction is right.
- A light that glows blue is thrown back by wood, earth and leaves too (`C_xBlue` in `GLM_Scene.frag`, 31.12.2026): their textures have next to no blue, so the blue
  sparks of a teleporter, though strong, lit nothing. What a texture lacks to its strongest channel is added by how much the light is blue; other colours
  stay as they are. White mixed into the light instead made the ground orange. With the stronger glows 0.2 ms more on an MX130 (Seat_11, Bast_22).
- Glows (`GLM_glow.c`; `R2_GLOW` 0: none, 2: the sprites only): each sprite whose picture is added to what is behind it gives light, its texture's mean colour (taken at
  the upload) times its area. Sparks come in hundreds, so their power is gathered on a grid of 5 units fixed in the world, by shares that
  change evenly as they move. Joining near sprites into one light instead jumped by up to 37 % from frame to frame, now 5. At most 32 are left,
  the weakest fade out first. The pass "glow" (`GLM_Glow.frag`) sums them once a frame on a grid before the camera, 48 x 27 points in 24 slices, as tiles
  of one small picture, with the way the light goes in a second; a pixel reads four values, however many lights. AMD card: 0.03 to 0.07 ms more, MX130 and
  Intel UHD 1.0 to 1.5, nearly all of it the four reads at every pixel (half the grid's points: 0.1 less). Summed per pixel, even with a list for each tile
  of the picture, an MX130 paid 1.6 to 5.5 ms. Objects that no glow reaches have pipelines without it. They throw no shadows: tried
  as lamps of the actors' shadows (29.12.2026), at most 0.08 % of a picture's pixels changed; most are too near the actor or too low. Beams, flames and
  splashes of lava are triangles; their textures are known by name (the table below), and they give light the same way, each triangle halved until no side
  is longer than a cell of the grid, so a beam lights along all its length. In a picture of them (Seat_11) that costs what glows cost anywhere, MX130 0.9 ms,
  Intel UHD 1.2, where sprites glow already (Bast_22) nothing more. A beam's pieces are put together in lumps once, in its own space, and stay so while it
  moves or flickers (up to 1.5 times as wide): halved again every frame, 40 beams in Whale_05 were 7000 pieces and 0.9 ms of the processor's time, and
  the grid's 256 corners were full, so what came last in the scene gave no light. Now 1024, and only those that reach into the picture are worked out.
  Both together (30.12.2026, Intel UHD, against Original): graphics card 4.9 -> 2.7 times, processor 2.2 -> 1.0 times, no difference to be seen.
- Metal, water and wet stone shine (`R2_SHINE=0` in the environment: nothing does): `vk_tex.c` knows them by the texture's name, the scene's shader adds the
  reflection of the glows and of the object's lamps that have a direction, coloured by the texture on metal, half as strong and in the light's colour on the others. The scenery's
  stored light has no direction and lamps that light by distance alone have none either, so both leave no highlight. Where a glow comes from many ways at once
  its reflection fades: it would follow the camera. Other surfaces pay nothing but the question.
- Light the scenery throws back on actors: worth building (measured 30.12.2026 above the floors of all sectors, fixed lamps against the scenery's stored colours; nothing hides
  anything in it, and texture colours are left out). Both are about as bright (medians 0.23 and 0.19 of full), but an actor's darkest side gets 0.10 from the lamps where the scenery on that
  side has 0.20, and in 26 of 68 levels more than half of the places leave a side black. The colour differs visibly in half of the places, most in Vulca, Bast_22, Boat and
  ile_10. So it is added as a weak fill from the side it comes from, on actors only; the lamps stay as they are.
  Built in `GLM_bounce.c` (`R2_BOUNCE=0` in the environment: none), without a baked grid or a file: a sector's faces are gathered once into lumps (6-unit cells, six sides, stored
  colour times the texture's mean), an actor's sum over the lumps within 40 units is one light per colour with a way it comes from, taken by the normal in the vertex shader. 2.5 times
  what one throw back gives: once is hardly seen. A sector new in the scene fades in over 32 frames, one that leaves keeps its lumps until a cut. Only a lump's own back hides it.
  A sector with more than 8192 lumps is gathered again with cells twice as large (21 of 665 in all levels' first 300 frames; before, the full key table was searched whole for every further
  piece: 870 ms in Boat01, now 8 ms at most on the same Mac); when all 32768 are used, the sectors out of the scene are dropped.
- Soft sprites (30.12.2026; `R2_SOFT=0` in the environment: none): a sprite that faces the camera fades over the last quarter of its half size, at most 0.5 units, before what is behind it.
  Not the ones without a depth test or drawn in front. In frames that have such sprites the blended triangles get a rendering of their own that reads the scene's depth (with samples: the first
  one's, resolved). Twice the way took the bright middle out of large glows. Nothing measurable on the MX130,
  0.7 to 0.85 ms on the Intel UHD. Seen seldom, then clearly
  (the explosions in Vulca_10).
- Water's shore (30.12.2026; `R2_WATER=0` in the environment: none): see-through water fades over its last 0.4 units of depth. The depth is the height between the surface and what is
  behind it, from the scene's depth and the world's up in camera space. Only level water seen from above: a fall lies close to its rock and would vanish. Surface kind `GLI_C_lSurfaceWater`,
  by texture name; it shines as wet things do. The water without blending (`cine_eau2`, `marais_eau4`) shows no ground, so nothing changes there.
  Costs up to 0.25 ms on the MX130 and 0.4 to 0.8 ms on the Intel UHD (Learn_30, Whale_05, Jail_10).
- Grass (31.12.2026, `GLM_grass.c`; Port Options, on the Graphics page as the Modern one is full, and the launcher: off (default: nothing is made or drawn),
  moderate or lush, no part of Quality; `R2_GRASS=0`, `1` or `2` in the environment goes before the setting).
  - Where, by texture name: `foret_sol0_txy` (`GLI_C_lSurfaceGrass`, the forest: Learn_10 to 60, Ile_10, Ly, Rodeo, Bast, Plum_00, Mine_10), `sol_mous_*`
    (`GLI_C_lSurfaceMoss`: Seat_10, Morb_20, Water_20, Poloc, Rhop_10; the pale path in it stays free) and `cime_sol_feuill01_txy` (`GLI_C_lSurfaceAutumn`, brown:
    GLob_10 to 30, a corner of Seat_10; it is all grass, so its colour is not asked). Not `vallee_fond1`, a valley with rivers seen from afar, and not the mud
    of the swamps. None on sand and flowers, against paths or under water. The Murfy stones have a colour key texture like leaves do,
    so holes in a texture are no sign that grass may go through: what has them counts as solid. A trunk's top has the ground's texture too: a patch is one if bark goes down along its border
    and it is all the grass of one object of the scenery (a bank held by roots goes on in the next).
  - Strewn once, at the level's load, over the scenery of all sectors (`SCT_fn_p_stBuildLevelScenery`): 0.4 to 0.7 s, 0.8 in the largest (Ile_10: 1.16 million
    clumps, 37 MB on the device and as much beside it, for a device made again).
  - Edges: where the ground ends at a river bank (`GLI_C_lSurfaceBank`, by texture name, so that a bank has it along gentle parts too), at another slope that falls
    0.45 a unit or more, or at nothing, an extra row stands along the edge and its blades lean over it as far as it falls. A row stands against walls too, its
    blades a little away from them and never past them; what is higher than 2.5 is taken for a wall also where it only goes through the ground. Stones and
    other still things that stand in the ground are closed up to in the same way, by their triangles at the ground's height, with lower blades before low ones,
    so that a stone's face can be read. Things that move, come or go keep the boxes below.
  - Light: the ground's texel and stored light, and what the scene's shader adds to the ground: the moving lights and what glows, summed once a vertex at the
    clump's foot, for the cells they reach. Whether the ground is green the texel alone says, so a red or blue lamp changes nothing (the climbing walls of
    Learn_10 light theirs red); only ground painted black has none. Actors that go about push the grass aside, other actors' parts are boxes without grass, both
    looked up each frame. The engine has no flag for the first: `SCT_fn_lActorWalks` goes by platforms, capabilities and collision zones; for the few with none
    of these (figures of the scenes, the laser doors of GLob_10 and 20) four parts or more tell it.
  - Distance: all of the setting's clumps up to 9 units, none from 62 on; they shrink into the ground before they go. One triangle a blade from 20 on.
  - The state of the game is the same with and without. The whole frame on an Apple Silicon Mac at 3024x1956, median of twelve views: Ile_10 1.8 ms without, 2.4
    lush; Seat_10 1.7 and 2.7. Not measured on a weak GPU yet.
  - Left: of the actors' shadows only the played one's falls on it. No level with grass was seen with a moving light on, so those were checked with one put there.
- Footprints (1.1.2027, `GLM_prints.c`; Port Options' own page, as the two for the picture are full, and the launcher: off (default: nothing is made or drawn) or on, no part of
  Quality; `R2_PRINTS=0` or `1` in the environment goes before the setting, `R2_PRINTS_LOG=1` writes each step).
  - Where, by texture name: `sable2_*`, `sabl_hum*` (`GLI_C_lSurfaceSand`) and `marais_sol*` (`GLI_C_lSurfaceMud`). Not the sea bed (`beach_sable_ss_marin`), not under water. The game
    has no snow.
  - When: the sole of each of the played actor's two shoes (the parts with `ray_rt_pied*`) is measured against the drawn ground each frame. A foot that was raised, is low and is
    slower than the actor has come down; one on its way forward is as low for a moment, but faster. The makers' own footprints (`fn_v_FootPath_*`) are dead in the retail game.
  - A print is the ground's own triangles, cut to the foot's rectangle, drawn after the opaque scene with twice its colour times what is there. So it takes the ground's light and
    shadow, and ends where the sand does. The dent and its rim are worked out in `GLM_Print.frag`. At most 512, the oldest go.
  - Checked by `tools/prints_check.py`.
- Lights are read as uniforms (30.12.2026): out of the storage buffer an MX130 took much longer where one lit surface fills the picture (the water of Nave_15, 5 lights:
  5.7 to 4.1 ms a frame; Intel UHD 14.8 to 12.3; Learn_30 as before). A light over the whole picture still costs it 0.45 ms.
- Bloom and tone map (30.12.2026, `GLM_bloom.c`, `GLM_Tone.frag`; `R2_BLOOM=0`, `R2_TONEMAP=0` in the environment: none): what is brighter than white, which only added colours and
  reflections can be, spreads around it, added in linear light. A quarter of the size, halved step by step and widened again. The tone map bends each channel alone from 0.9 on; with the hue
  kept, as before 28.12.2026, the white middle of sparks and beams became a flat blue. Time a frame: MX130 0.3 to 0.5 ms, Intel UHD 0.9: most of it for reading the scene once more, the small
  steps nearly nothing, the rest for the read at every pixel. So a frame in which nothing can be above white leaves it out.
  Two limits (31.12.2026), so that Rayman is seen in a laser beam (Bast_22) as in the original, which cuts at white after every triangle: the bloom grows to half of white at most
  (`C_xDense`), small halos stay as they were; and under a see-through object the added light goes down to white first (`C_lLimit`, the smaller of the two, one draw more), only
  after added triangles and not under water.
- Lamps, lava and gold bloom (1.1.2027, `bBright` of a texture's look, by its name; `R2_BRIGHT=0` in the environment: not): opaque, so never above white by themselves. The
  scene's shader adds a share of the bright texels: a lamp's glass and the yellow of lava 0.9, lava's red a third of that, its crust nothing. Orange gets less green, or it would
  turn yellow where its red is at white already. Gold 0.25 of its lit colour: it stays dark in the shade. Only while the bloom is on. They light nothing: the stored colours have
  their light. The pirates' windows (`amiral_vitro*`) are left out: they are drawn see-through.
- Anti-aliasing and render scale under Modern (30.12.2026, 1920x1080). With more than one sample a cut out texture (leaves, nets) gives the share of the pixel inside the cut as
  sample coverage (`GLM_Scene.frag` `C_bCoverage`): before, only the triangles' edges were smoothed. It costs nothing measurable. Modern's GPU ms a frame, Learn_30 / Water_10:

  | Samples, scale | MX130 | Intel UHD |
  |---|---|---|
  | 1, 100 % | 3.6 / 2.4 | 6.1 / 6.0 |
  | 2, 100 % | 5.7 / 4.4 | 10.3 / 10.4 |
  | 4, 100 % | 5.6 / 4.4 | 16.0 / 12.8 |
  | 8, 100 % | 7.0 / 5.6 | 21.7 / 21.4 |
  | 1, 150 % | 8.4 / 6.2 | 14.7 / 13.2 |
  | 4, 150 % | 12.3 / 9.8 | 33.8 / 28.8 |

  So 4 samples fit 60 pictures a second on the MX130 with room, on the Intel UHD hardly.
- Settings (30.12.2026, Port Options "Modern graphics"): `ModernShadows`, `ModernGlows`, `ModernBloom` in `ubi.ini`, asked for at each frame. Quality is no setting of its own: a press writes
  the values below, and what it shows is read off them (Custom: none of these). Modern's GPU ms a frame in Learn_30, 1920x1080:

  | Quality | Shadows | Glows, bloom | Anisotropy | Scale | Samples | MX130 | Intel UHD |
  |---|---|---|---|---|---|---|---|
  | Low | on | off | 1 | 100 % | 1 | 2.0 | 3.5 |
  | Medium (default) | on | on | 1 | 100 % | 1 | 3.5 | 6.1 |
  | High | on | on | 8 | 100 % | 4 | 5.4 | 15.4 |
  | Ultra | on | on | 16 | 150 % | 8 | 15.7 | 55 |

  Shadows stay on in Low: they cost little, and without one a jump's end is hard to see (Modern never draws the original's round shadow).
- Motion vectors (30.12.2026, `GLM_motion.c`, for the TAA; test switch `R2_MOTION` 1 to 3): what stands still from the depth and both cameras in one step, what
  moved by itself drawn once more over it with an exact depth test. Sprites and see-through triangles have the motion of what is behind them. Without MSAA only.
- TAA (30.12.2026, `GLM_steady.c`, `ModernTAA`, off by default; in the place of MSAA): eight places in a pixel by turns, the last result moved by the vectors, limited to the
  colours around the pixel (its share 0.9, down to 0.6 where the pixel moves 8 or more a frame), textures one level finer. Scrolled textures (water, lava) have no vectors and
  were smeared: they are marked, the share is halved there. Mean difference from a picture with 4 samples at 200 %, camera still: none 0.46, MSAA 4x 0.44, TAA 0.32; in motion it is
  up to a third above MSAA's, mostly in water, lava and changing light. Thin lines stay whole where MSAA 4x breaks them up.
  Its step costs what it reads, whatever the images' formats (31.12.2026, Full HD, Boat01): 19 reads 3.5 ms on the MX130, 11.5 on the Intel UHD, 0.70 on an Iris Xe; 13 reads 2.0, 7.7
  and 0.47, and nearer to the fine picture in all 8 pictures: four neighbours limit the colours instead of eight, two corners in turns are looked at for an edge. Tried and left: a
  smaller format for the result, gathered reads, the depth image for the edges (no gain); no look for edges (0.2 ms less on the MX130, but moving figures get steps); one read of the last picture (blurs).
- Below 100 % render scale (31.12.2026, `GLM_enlarge.c`): the driver keeps its target at the window's size, so text and displays stay sharp; Modern draws the world smaller, textures
  as finely as at full size, and enlarges the finished picture in one step: FidelityFX Super Resolution 1's first step where the four pixels around differ by 32 of 255 or more,
  Catmull and Rom's curve elsewhere. Full HD, Boat01 with TAA, GPU ms a frame on the MX130: 100 % 7.6, 75 % 6.1, 50 % 3.8, of which the enlarging 1.5 (Intel UHD 4.0). Mean
  difference from a picture with 4 samples at 200 %, eight pictures in motion: at 50 % 0.5 to 1.6 where plain stretching has 0.9 to 2.2, at 75 % 0.4 to 1.3 (0.6 to 1.5), at
  100 % 0.3 to 1.0. FSR 1 as published took 3.4 ms (its sharpening 0.8 of it) for 1 % less difference; the curve alone 0.86, but slanted outlines get small steps.
  `R2_FSR=0` in the environment: the driver's plain stretching, for comparisons.
- Natural water (1.1.2027; "Water detail" on the Modern graphics page's Water page, `ModernWater`: off the water as before, low the light kind, the default, medium all of it;
  of the quality levels low has it off, medium low; `R2_RIPPLE` in the environment says it for a run: 0, 1 or 2): see-through water ripples, bends what is under it, gets darker with its depth and has foam along its edge
  (`GLM_Water.glsl`, `GLM_water.c`). Only its look: the surface stays where the game has it. The ripples are a picture that is drawn anew each frame (`GLM_Ripple.frag`) and lie on the water's
  texture, so the game's scrolling takes them along. The kinds come from the texture's name, the object's size and its scrolling (`GLM_fn_ulWaterKind`):
  - a river goes along with its texture, glitters, and has a net of light on its ground;
  - a sea is large and scrolls slowly: waves roll in from the north, which is right for the beach of Whale_05, and run up the sand, drawn on a strip around the surface (`GLM_fn_vAddSwash`);
  - what does not scroll stands (lakes, ponds, the main menu): sparks, rings, a line that laps at the banks, a colour of its own below, and it mirrors waterfalls, too;
  - a swamp (`marais_eau`) is murky and slow, with bubbles; a waterfall gets a second sheet, and foam and waves where it lands (`GLM_fn_bAddFall`, 8 at most): the middle of its lowest edges,
    each by its length, and the foam is a disc around it;
  - Ly's walks (`Ly_10`, `Ly_20`) are high up in mist with nothing under it, drawn with a forest water's texture: the level's name tells (`GLM_fn_bMistLevel`). It stays as the game
    has it, without ripples or reflections, but thicker and thinner in slow billows (`GLM_fn_xMist`).
  From under water the surface bends what is above it and is a dark pane where it is looked along (`GLM_fn_vFromBelow`: the menu's Delete). On low the water is the light
  kind (`GLM_fn_bRichWater`): nothing under it is bent, so the picture below is not copied; no out-of-focus ground, no net of light, no eddies, one size of ripples, and the edge is only
  known from the ground behind it. Acid and lava are as the game has them.
  Each kind of see-through water has a program of its own (constants 7 to 9 of `GLM_Scene.frag`, `GLM_gs_a_ulKind`), so what is no water does not pay for it: with one program for all,
  a level without water took 0.5 ms more on the Intel UHD, and the sea alone is a tenth (Intel) to a fifth (MX130) faster on its own. With anti-aliasing the samples are mixed right into the picture that the water bends.
  GPU ms a frame, Full HD, Whale_05 with the sea over three quarters of the screen (2.1.2027), without reflections: Intel UHD / MX130: the water as before 11.9 / 4.9, low 15.2 / 5.5, medium 19.3 / 7.2
  (as first made, in one program: 22.5 / 8.0); a swamp over half of it (Jail_10) 6.1 / 1.4, low 10.7 / 2.5, medium 15.3 / 3.7; a level without water (Earth_30) as before. The cards' clocks differ from run to run.
  What is left is spread over all of it: ripples, flow, foam and the ground a tenth to a fifth each. On an M1 Pro, 1280x720 on a 1080p screen, MSAA 4x, before this, river (Learn_10) /
  sea (Whale_05) / lake: the water as before 1.9 / 2.1 / 2.0, the light kind 2.6 / 3.8 / 2.8; with reflections 2.7 / 3.7 / 3.1, all of it 3.4 / 5.2 / 4.4.
- River stones and fish (2.1.2027; "Underwater pebbles", `ModernPebbles`, and "Water wildlife", `ModernWildlife`, both off by default, on the Water page and with any Water detail; `R2_PEBBLES` and `R2_FISH`, 0 or 1, say it for a run):
  at a level's load `GLM_pebbles.c` looks for faces with the river bed's textures under water and strews loose stones on them, at the same places each time, more and smaller ones at the
  banks. A stone is no mesh: `GLM_Pebble.vert` makes its shape from its number, round ones close by; in shallow water they are pressed flat. On the way it finds places that are all under
  water, and in those `GLM_fish.c` has fish in three colours, one alone, two or three, or a school of up to 14, which swim from one to the next and dart away from the played actor;
  `GLM_Fish.vert` has their shape. Each school has a height of its own between the bed and the surface, or what juts out below that, and where there are 5 units of room or more there are
  schools over each other, three at most. A sea's bed counts as well (`bSeaBed` of the texture's look: Whale Bay and others), with water up to 60 units over it, larger fish and stones in colours of their own, and places
  farther apart; the stones are four times as large (`C_xGrown`) and seen from four times as far, as one swims high over them; stones lie there only from a depth of 1 on, as the shallow seas are far away and as wide as the sky.
  Both take the bed's light, not the moving lights or Rayman's shadow, and are for the look only. Both write nearly the bed's depth, so the water draws no foam around them; the fish only for a camera over the water.
  `tools/pebbles_check.py` checks both on made-up beds.
- Spray at waterfalls (2.1.2027; "Water detail" medium, `R2_SPRAY`): 32 puffs that face the camera rise where a sheet lands, drift outwards, grow and thin out (`GLM_spray.c`,
  `GLM_Spray.vert`). The falls are those the water's foam knows, and the steep faces of a stream's own water, 4 units high or more; each one's foot is put on the highest water over its
  end, as the main menu's sheet goes on far below. Drawn after all blended triangles, faded before what is behind them by the depth, not lit, as the sheets are not. None from under
  water. `tools/pebbles_check.py` checks where they stand.
- Wet from the water (2.1.2027; "Water detail" medium, `R2_WET`): the played actor's parts that were under water, and a little over it, are darker and shine once it is out, and drip;
  after 16 s of the game's clock it is dry (`GLM_wet.c`, `GLM_Drop.vert`). It goes by the drawn parts of the played actor, not by their names, so any skin gets wet. Water is what
  `GLM_prints.c` gathers as such, unless a floor is between; under a hole in the surface, as The Fairy Glade has one, the actor is still in it. `tools/pebbles_check.py` and `tools/prints_check.py` check it.
- The camera under water (2.1.2027; "Underwater camera", `ModernUnderwater`, off by default, on the Water page; `R2_UNDER`, 0 or 1, says it for a run): the finished picture sways by up to
  2.2 % of its height, its rim is soft and turns to the water's blue, it loses some red, and light falls in from above in beams (`GLM_Tone.frag`'s second kind, so nothing is spent without it). `GLM_under.c` says how much:
  from none at the surface to all of it half a unit below, over 0.2 s at least where the picture cuts. It goes by the camera, not by Rayman, with the faces of `GLM_prints.c` and under holes
  in the surface as the wet look does; displays and text are drawn later and stand still. It costs 0.5 ms a frame at 1280x720 on an M1 Pro, only while under water. `tools/pebbles_check.py` checks when it is there.
- Level water mirrors what is on the screen (31.12.2026, "Water reflections", on the Water page, of the quality levels ultra only): the scene without its blended triangles at half size, 12 steps
  along the reflection's way through the depth, a weak share that grows towards the horizon; what the screen does not show is not mirrored. Full HD, GPU ms a frame on the MX130:
  Whale_05 1.1 to 2.7 more (0.2 of it the half-size picture), Learn_30 0.4 to 0.8, levels without such water nothing; on the Intel UHD about 6 in Whale_05 (30.12.2026). Fewer steps or
  only the flattest angles did not bring it near 0.5, therefore ultra only. `R2_MIRROR=0` or `1` in the environment goes before the setting.
- No ambient occlusion (built and measured 30.12.2026: half size, 8 places a point, from the depth of the opaque triangles): 1.6 to 2.1 ms a frame more on the MX130, 5 to 6 on the
  Intel UHD, and hardly to be seen (0.01 to 0.2 of 255 in the mean of six levels): the scenery's stored colours have their dark corners, the actors their shadows.
- Lava and acid give no light of their own (measured 29.12.2026, the 15 levels that have some): the original lights them already, the scenery in its stored
  colours, the actors by the lamps of their sector. An actor 1.5 above the lava of Earth, Helic and Plum gets a red of 0.7 to 1.2 (1 is full), above the acid of
  Cask_30 and Morb_00 three quarters of its light are green; more would count it twice. Without such lamps are Boat01, a few small patches in a blue light,
  and backdrops or single pools (Rhop_10, Bast_20, Bast_22).
- Kinds of surface by texture name (survey of 29.12.2026: every element of the 70 levels, and which texture each pixel shows at the start and 5 seconds
  later; each name looked at as a picture, the large ones in their scene). The engine has no such mark, so a kind is found by the name when the
  texture is uploaded. Area: of one element, median / largest, in square units; share: of the picture, mean over all levels.

  | Kind | Names (`_txy`, `.tga` left out) | Levels | Elements | Area | Share |
  |---|---|---|---|---|---|
  | beam | `faisc_mort`, `faisc2`, `faisc2_tourelle`, `faisc2_tourelle_bleu`, `laser_map03` | 11 | 54 | 47 / 1309 | 0.28 % |
  | beam's end | `faisc_centre*` | 8 | 29 | 1 / 17 | 0.01 % |
  | flame | `flamp_*`, `boule_de_feu*`, `flash1` (as triangles; as sprites they glow already), since 31.12.2026 `inte_ampoule*` (the bulb of a switch, drawn only while it is lit) | 8 | 67 | 14 / 382 | 0.03 % |
  | lava | `temple_terre_laclave*`, `temple_terre_lave`, `grotte_lavetest*` | 11 | 233 | 854 / 135947 | 1.08 % |
  | lava splash | `plouf_lave*` | 4 | 20 | 68 / 1653 | 0.01 % |
  | acid | `mor_likid*` | 4 | 29 | 537 / 17401 | 0.03 % |
  | fruit, wet since 01.01.2027 | `prune2_*` (the plum) | | | | |
  | water | `eau_eau`, `eau_moove*`, `eau_morf`, `eau1_anu`, `eau2_anu`, `cine_eau2`, `foret_eau*`, `marais_eau*`, `ecume_anu` | 29 | 120 | 1346 / 595960 | 2.12 % |
  | metal | `pirates_fer01`, `cime_tuy0*`, `machines_*`, `machine_base_tuyo`, `bat_amiral_*`, `petigalion_*`, bars, cages, chains, barrels, the robots' parts; since 01.01.2027 `boulet03*` (the cannon ball, and torches with its picture), not in the counts | 51 | 1269 | 55 / 82786 | 6.62 % |
  | wet stone | `morbie_pass02`, `eau_sol*`, `eau_frise*`, `eau_mur*`, `eau_bigporte*`, `beach_roche_ss*`, `fond02` | 19 | 427 | 730 / 590300 | 2.91 % |
  | crystal, ice, gold | `cryst21*`; `eau_glace*`; `pirate_tresor*`, `ptiz_cour` | 1 to 3 each | 43 | | 0.02 % |

  What follows from it: metal is worth the most, then wet stone and water. Beams are few but the brightest thing
  where they are (Bast_22, Boat02, Seat_11). One element of lava can be a whole river, so its light has to come from its triangles, not from its middle; and the
  scenery beside lava and acid has their red or green in its stored colours already (Helic_20, Earth_30, Cask_30), so there it is for the actors.
  Lit windows and lamps (`pirates_lampe01`, `amiral_vitro*`, 37 levels) and the shafts of daylight (`cime_lumierety`, 28 levels) are left out: the stored colours have their
  light. Names mislead: `templ_feu_*` is painted stone, `cime_lumierety` no lamp.
- Every pipeline is made while a level loads or at start, none during play.
- Where the device lacks what this needs, Modern is not offered and Original runs.

## Skins

A body part's geometry or its textures are swapped as it is drawn; the engine's objects stay the original's, for
collisions, morphs and scripts. `GLI/GLI_skins.c` keeps the loaded objects that are parts of a character (and the pictures of a ball with the plum's leaves, below),
found by their textures' names (`textures_personnages\divers\...`, Rayman's `ray_...`: a level may have
parts of its own), and answers what is drawn
for an object. Two places ask it: the draw (`GLI/VisuaSet.c`) and the modern renderer's list
(`SCT/SctScene.c`), so all renderers show the same. A skin is freed with the level block of the object it
stands for, after its GPU twins. `RaymanSkin` in ubi.ini names the skin: `original` (default), `smooth`,
`ly` or a skin file without its ending; `RaymanColor` which of that file's entries.

- **Smooth Rayman**: the part itself with curved triangles (PN triangles, `GLI/GLI_smooth.c`),
  16 for one, fewer pieces where that would be over 2500 points. The original's points keep their places and
  their numbers; baked light, normals and UVs run straight between them (the curved normals of PN triangles made
  spots on Rayman's brow and soles).
- **Smooth NPCs** (`SmoothNPCs` in ubi.ini, 0 by default; Port Options, Display): the same for everyone else but the robots:
  the objects with a texture of the folder `textures_personnages\divers`, unless one is a robot's by the start of its name (the pirates,
  Razorbeard, his machine, the walking one, the barrels with a gun), and some others': the crystal arms of the guardian Axel, Murfy's head
  (his eyes are another object that stands on it, and a rounder one hid the pupils), and the head of the bonus level's fairy (a rounder one came
  through the hat), and what is flat: the butterflies, and the wings and tail of the bird. Their heads asked for two things more, which Rayman's
  parts are made without, so his are the same as before. Nothing rises over an element with holes or a see-through one that lies close
  on the part (the eyes of a Globox's child, Ly's ears): the triangles under it stay flat. And points nearer to each
  other than a hundredth of the part's radius bend their edges alike: the lips of a shut mouth are two edges that almost touch. An edge with the same normal at both ends stays straight (a flat sheet).
  The crab's back is open below: that rim is a curve through its points (`GLI_C_ucSmoothRim`), but for sharp corners. It is asked for the crab only:
  elsewhere another part meets the rim.
  A morph's copy (the whale's body swims by them, Uglette's talks) has a skin that is moved between the two parts': the end is made again
  with the start's triangles, so both have the same points. Rayman's morphs are still drawn as the original's.
- **The shell** (on legs and as the rocket, `textures_metaux\obus...`), with the same switch: PN triangles keep its six corners, so it is
  turned instead (`GLI_fn_p_stMakeShellObject`, 64 triangles for one). Its points are two rings and a nose; round about, each
  point goes from the hexagon to the circle through its corners, and lengthwise the radius follows a curve through the three. A
  part that is not built that way (its feet) gets curved triangles as the others.
- **3D objects** (`RoundObjects` in ubi.ini, 0 by default; Port Options, Display): four pictures of a ball are objects of their own with one
  point and one sprite: the plum (`prune2_nz`; its leaves are triangles in others), the cannon ball (`boulet03_nz`), the bomb
  (`bombe_boum_nz`) and the machines' joints (`tallpi_boules2_nz`). `GLI/GLI_ball.c` makes a ball in their place, as wide and high as the
  sprite and as deep as it is wide. The plum's leaves are cut as
  the smooth Rayman is (24 triangles become 384). Each picture has a light painted on it, which would turn with the ball. So the ball's skin is a triangle of the picture
  beside that light (`gs_a_stBall` in `GLI/GLI_skins.c`), once for each eighth of the ball and mirrored in its neighbours. Its three sides
  are as long as each other, so the picture is not drawn out; a picture wrapped round the ball was, along the middle, and it was squeezed at
  the top and the bottom. The eighths are tilted, so that the mirrors do not make a face. A sprite is drawn as bright as it is painted and a
  ball is lit, so the ball has a material of its own with more ambient and diffuse light. In Modern graphics each ball also has the light
  its picture was painted with, at the same place for every camera (`GLM_fn_vPaintedShine`): with the lamps' alone they looked dull. The lamps shine on the plum
  (the surface "wet"), the joints, the cannon ball and the bomb ("metal"), and no actor's shadow falls on a ball: it ended in the steps of the flat
  sides. Leaves and hands reach into the plum, and lay before the flat picture. So it
  has one depth all over, that of its picture and 0.15 radius more (`GLI_fn_xGetFlatDepth`): they lie before it in the same places.
  Only the lower hand is drawn behind it (`GLI_fn_xGetHandOffset`), as if the plum lies on it. The sprites of 53 levels were listed a hundred pictures after their start; the others are eyes, lums and effects.
- An element of a copy has 768 triangles at most: the clipping of the original renderer has room for about 1000
  and does not look.
- He stays rounder while he is see-through (after a hit). The lists such triangles are sorted in have 16384 places for it, the
  original renderer's (2048 before) and the modern one's (8192 before): 6000 of his triangles were
  counted there after a hit (what is seen from behind is left out; all of them are some 11000), and at most 700 of a level's own
  in the first four seconds of 53 levels. The buffer they are drawn from holds 1000 and is now emptied when it is full
  (`GLI_CopyStagedBlock60`, `tools/list_check.py`).
- **Skin files** (`GLI/GLI_skinfile.c`): a skin is a `.r2skin` with up to 32 textures, each for one of the original's by its name, and
  the entries it has in the menu: a name, and whether the parts are the original's or the rounder ones. They are looked for in `Skins`
  beside the program (a macOS app: in its Resources), then beside ubi.ini; one there takes the place of the program's of that name.
  `tools/skin_pack.py` makes one from a folder of PNGs and describes the format; a reader skips sections it does not know, so a file can
  hold more later. Nothing in a file is believed: checksum, counts and indices are checked, and a damaged one is left out.
- **Which skins there are** (`GLI/GLI_skins.c`): one list for all, Ly as well: first what the game makes itself, then the files beside the program, then
  those beside ubi.ini, each folder by name; of two with the same name the later one is used, and the earlier one when that is damaged. At the start only the one ubi.ini names
  is loaded. The others follow when Skin select is opened (0.3 s for Ly and ten files), so who never goes there does not wait for them. The driver has
  only the chosen one's textures; another's are loaded when it is chosen or looked at there (`GLI_fn_vLoadChosenSkin`). They have the sizes
  of the file and the holes and the tiling of the originals they stand for; one the level has no original for is not used.
  The texture is chosen as it is selected (`GLI_vDoMaterialSelection`, `GLI_fn_vGetSceneMaterial`), not in the material: an eye's
  material changes its texture while it is drawn. So a morph, a see-through Rayman and the Rayman of the cutscenes have the skin, too.
  Not: the picture of him beside the life bar, and Dreamcast levels.
- **Dark Rayman** (`Skins/darkrayman`): pictures drawn for the port, none from a game; the build makes the file from them. He has no
  pupils: their texture is one hole. Under Modern his eyes glow (`glows` in skin.json, `C_ulLuminous` in `GLM_Scene.frag`): what is
  yellow and red in their texture takes no light, and its red and green go above white, which the bloom spreads. Not in the other
  renderers, and not on the select screen, which the scene's passes do not draw.
- **Pieces** in a skin file: shapes, and which original part each stands for, with its place. The part is found by its points, else
  by its kind (head, torso, hand, foot, two strands of hair, scarf; from its textures' names) when its size is about the usual one.
  What has no piece stays the original's: the hair as a propeller, the big parts of some levels. Until the driver has the file's
  texture, the original part is drawn.
- `tools/arena_skin.py` makes files from the reader's own Rayman Arena disc, `tools/rayman3_skin.py` from their own Rayman 3, and
  `tools/skin_file.py`, which both use, describes the format. No file of those games is in the repository or a release.
- **Rayman 3's Rayman** is pieces, as Arena's is. The files are of the same kind, little-endian, and his body is in `fix.lvl`. His hands
  are models of their own with their own texture, so a suit's file has two textures and each piece says which one it has. His hood takes
  the place of the scarf, for which there is a triangle too small to be seen. The open mouth is his jaw moved as far as his own moves do.
- **Rayman 3's Hoodlum** is a character of his own (below), from `wood_10`, one of the levels he is in: `tools/rayman3_character.py`, `tools/rayman3_hoodlum.py`.
  His gun and his balloon are meshes without bones and become a bone each; a balloon that is not there has no size. He wears a robe and has
  no legs, so the two bones of its hem are his feet where he does as Rayman does, with the gun on his back. What he does
  fits what Rayman does at that moment: he jumps as Rayman does, with the somersault, and his balloon is out only where
  Rayman's hair is a propeller. He lands without a sound.
- **The Hoodlum's shots**: the ball starts at Rayman's hand, which the game decides: beside the gun, 0.85 ahead, in turn 0.58 to the right and 0.24 to the left.
  So he turns until the muzzle, 2.2 to 2.9 ahead, is on the ball's way, in a move for each hand, and his gun kicks after the ball has left.
  By one hand he shoots as from his balloon.
- **His skins**: the hat in orange is another texture on the same model, so a second look in the same file. The one with a beret has
  a model and a gun of his own, from `wood_50`, on the same 12 bones: a file of its own with the moves of `wood_10`, which the menu
  puts under the same character by its name, `BERET HOODLUM`.
- **Hands on a barrel**: a hand goes along with its forearm, which the game turns the shortest way from the pose at rest. So that pose
  decides where a palm looks to, and for who has open hands it is a move of its own: as it stands, with the palms turned so that they
  are on the barrel when the forearms go to it (`with_palms_in` in `tools/body_bones.py`).
- **A character of its own** (Globox and seven others): a file can hold one body with bones, its own moves and a table from each of the 312 states
  of Rayman's family to a move, in place of pieces. `GLI/GLI_skinbody.c` makes an object of every frame when it is first shown,
  with a GPU twin, and draws the morph between two: two frames of a move, or for 0.1 s the last frame shown and the next move.
  A walk goes with the speed over the ground (half to twice its own), a move that ends with the length of the state (0.6 to 1.8
  times). `HIE/HieSkin.c` steps it after the logic and gives both walks of the scene the body as one more module of the
  main actor, with his matrix, in place of his parts. Position, collision and logic stay his. He is drawn himself while he is
  lit per point, and where the main actor is of another family and has no Rayman on it.
- **Riding**: on a shell, with legs or flying, the main actor is the shell, and behind the snake a skier of a family of his own. Rayman is a part
  of their animations, and a body rides as he does in them: `GLI/GLI_raymoves.c` reads those two families as it reads his own (from `Astro_00`
  and `Ski_60`, the smallest levels that have them; they are the same in all), and their states follow his 312 in the skin's table. The body
  sits where he sits: what is straight under its waist, between its legs, is where the lowest point of his torso is, turned as that is. Its feet are
  where his are, and its hands as near as its arms get. So it jumps, turns over and leans with him. A state without him has no body
  (`GLI_fn_bIsRaymanTorso`). Without those levels it has one pose, that of the water, under his torso.
- **Shots** of a body: Arena's shot moves the upper body only, so `tools/arena_body.py` lays it over what the legs do (standing, running,
  the four ways round a target, falling and swimming, flying, a ledge) and writes a move for each. Rayman's shot is a state that throws, in which the
  ball leaves after a tenth of a second, and one that follows through; the frame where Arena's leaves the mouth, the cannon or the hand is
  put on that moment. On a ledge or a net the arm that holds on and the trunk stay still, only the head and the other arm shoot. Globox
  blows himself up to fly: what hangs on such a part keeps its size and place there and is only turned. The ball itself and where it
  starts stay Rayman's. Both of his hands' shots are the character's one.
- **A body that does as Rayman does**: a body has no move of its own for everything he does. Arena has none between two walls, with a keg,
  under a net and in water; Ly has some ten in all. In those states the game makes the pose from Rayman's own animation: where his hands and
  feet go, the body's go, and its arms and legs bend to get there. What a file says for it: its bones (`BONE`: which hangs on which, which are
  arms and legs, how large the body is against him) and the states (`FOLW`). A state that is not in that list keeps the body's own move, and a
  file without the two sections has its own moves only. What holds him in a state is in one table for all bodies, in `GLI/GLI_raymoves.c`: his feet,
  his hands, the one that is up, his torso, the barrel he carries, or two walls. `GLI/GLI_bodymoves.c` makes the pose from that:
  - By his hands (ledges, nets, purple lums) the hands go where his are; on the ground the feet; else his torso says where the body is.
  - Ahead under a net he goes from hand to hand, and the other one swings far below: the body hangs on the one that is up, which is exactly where his is.
  - Between two walls hands and feet go as far as the walls are, each by its own points. Arms too short for that stretch.
  - A barrel is on his bent back, where a body of another shape has no room. So the body stands on its own spot, and the barrel is seen on its right
    shoulder, or on its head where that is in the way: where it lies lowest on the body, found once from its faces as it stands bent like him. Its hands go to
    the barrel's sides, as far down around it as its arms need. Only the draw is moved (`HIE/HieSkin.c`): for the game the barrel is where
    it always was. How much of the way it is moved depends on the barrel's place only, all of it where he carries it and nothing of it where he lets it go,
    so there is no jump when it is thrown. What he carries is the actor that is where a part of his animation is that is not seen.
  - Arms and legs have one to four bones. A foot that hangs on nothing, as Globox's, is put down as a whole.
- **His animations** are read from the level `Ly_10` beside the one that is played (`GLI/GLI_levelfile.c`), not from the family that is loaded: so
  a body is posed the same everywhere, also where the main actor is of another family, and can be checked without the game. They are read once (about 0.15 s, with the two families he rides in), when a body is first worn or
  shown; who plays as Rayman never reads them. The level's file is let go right after (9 MB); his poses stay (2 MB), as another body may need them.
  A pose is made when its move is first needed. Where that level is missing, or is not as the PC version has it, the log says so once and every
  state has the nearest move of the body's own, which the table of the file names for it.
- **Parts with more than one shape** (`FORM`, optional): a hand that is open or a fist, eyes that close. Every frame of a move says which shape
  a part has, and for the poses made from Rayman's the part says it for each kind of hold. Ly has ten of them; Arena's characters have none.
- **Holes**: a texture of a file in which something has alpha 0 is drawn cut out, as Tily's wings; one without is solid.
- **Swinging** on a purple lum: Rayman's hand is at one place in all four of his moves, and the line the game draws ends there. The converter
  puts the hand the character hangs by at that place in every frame.
- **Sounds**: a file with a body may have sounds, and a table of which stand for which of Rayman's sound events (`HIE/HieSkinSnd.c`, asked by
  `SND/sound3d.c` for every sound that starts). Only the resource is replaced: the event stays Rayman's, and with it place, distance and the stop of
  a sound that goes round. His voice has event numbers of its own (0x5A and 0x5B, some in 0x3B), as have the helicopter (0x3F) and the ball he bounces
  (0x3E000B, silent for a body). Water and the energy ball stay the game's. `tools/arena_sound.py` reads the voices from the banks of Arena's
  battles and makes each as loud as the one it replaces. What a character has no sound for stays Rayman's: the propeller of the Razorwife, and
  its end for the Teensies and Tily. Dark Globox has Globox's propeller and jump; his own cry is as long as the jump.
- **Steps and waits**: a body's feet touch the ground at other times than Rayman's, so his step events (0x3D0001, 06, 08, 09, 0A, 12) are silent for
  a body, and a third table has what is heard at which frame of its own moves (`HIE_fn_vPlayMoveSounds`). Arena keeps those frames in the files of its
  levels, a list for each move of each character; its steps do not differ by ground, so the game's are heard in water and on marsh (sound materials
  5 and 1), and so is the landing. A long wait has its own music or voice in Arena. It is heard at most every 15 seconds and ends with the move.
  Dark Globox has none there, and has Globox's with Globox's wait.
- A body and the pieces of a file are see-through when he is (after a hit, when he comes back).
- The objects made of a body's frames, and their GPU twins, are freed when a level is left (`GLI_fn_vForgetBodyFrames`): one character with all his
  moves takes up to 48 MB on the GPU.
- **Cutscenes show Rayman**: their director (`Gen_Cinematique`) hides the main actor and has another one, of a family of its own, play.
  So the body goes at the cut without a test for it. A talk or a scene during play in which he only gets no input keeps the body.
  Three of his states have no parts at all: then no body is drawn either.
- Which move stands for which state is in `tools/arena_body.py`. What the states are was seen and measured in the game,
  each state of the main actor for a while at one place, with his way over the ground. Riding
  has no move in Arena; Dark Globox is only in its battles: he climbs, hangs and is hit as there, and has the wait,
  the walk, the run, the side steps, the slide and the pull-up of Globox. `tools/arena_borrow.py` carries those over: both models were made
  in the same stance, so each of his 23 bones turns as the one of Globox's 17 at that place, his feet go where Globox's go, and the knee,
  which Globox has not, follows.
- **Ly** (`GLI/GLI_ly.c`) is the same thing in memory as a file with a body: bones, moves, states that follow Rayman, sounds, a texture. The one
  difference is where it comes from: the game's own levels, so nothing is added to the game and nothing is asked of the player.
  `GLI/GLI_levelfile.c` reads the fix and the levels `Ly_10` and `Rhop_10` beside the level that is loaded (about 0.1 s): their blocks
  are decoded and looked up by their PC addresses, and nothing of them is given to the engine. Her family is found by the number of its
  states, her bones and the texture of her torso, not by an address. Her shape is one mesh of 17 bones; tail, shoes, hands and eyes have
  more than one shape, and each frame says which (`GLI_tdstSkinForms`, as `FORM` in a file). Left arms, hands and feet
  are the right ones' objects with a scale of -1 in the family's table, hers and his; it also says which of his is which. Her pictures are laid out in one texture, painted
  from Textures.cnt when the driver asks for it (`p_fn_bPaint` of a texture), so an HD pack for them is not used;
  the key colour of an `_nz` picture becomes see-through there. Levels that are not as the PC version has them: no Ly in the list, and a line in the log.
- **Her moves** (`GLI/GLI_lymoves.c`): standing, waiting, walking, running, jumping, falling, landing and the somersault are her own. The helicopter is her
  floating in meditation from `Rhop_10`, with a way into it and out of it that turns bone by bone, so that no limb gets shorter; she
  floats so, too, while she appears in a level. In every other state she does as Rayman does.
- **Her voice**: samples of the game's banks 206, 143 and 31, by name. The events of his jump, his death and his helicopter play hers, the
  rest of his voice is silent (she has nothing for being hit); steps, landing, water and the energy ball stay the game's. Without the banks: Rayman's voice.
- A file has textures for the original's parts, pieces or a body, never two of them. With pieces or a body the entries of the menu are
  colours: each has the texture of its own number, for the same shapes.
- **Characters and skins** (`GAM/GAM_characters.c`): the menu has characters, each with skins. A file without a body has skins of
  Rayman, a file with one is a character, and each of its colours a skin. A body whose name ends in another's (`DARK GLOBOX`,
  `GLOBOX`) is that character's.
- **Select screen** (`GAM/GAM_skinscreen.c`): a list of the characters, then one of the skins of the chosen one (both from
  `GAM/GAM_characters.c`), with what is under the bar shown beside it. It lies over the Skin select page, whose scripts stay as they
  are. While the page's title is there it holds the menu's keys (`IPT/Specif/sdl_ipt.c`: the entries are read, then set to not
  pressed), writes its own lines and leaves out the menu's pointer. Only Enter writes ubi.ini. It closes the page with a rule of the
  page's own that does nothing until it is asked to (`fn_vAddCloseRule` in `GAM/GAM_advset.c`).
- `HIE/HieShow.c` draws the character in the fixed view, between the scene and the texts, so every renderer shows it. Its
  idle (state 0) is played from the family's animation into matrices of its own: the Menu level has Rayman's family and
  parts too, but not him as its main actor. Without the family, or without room for the rule, the page is used as any other.
- On a Dreamcast level neither a file's shapes nor a body are drawn: he has objects, textures and a family of its own there. The texture tells
  (`GLI_fn_bIsPvrTexture`); without the disc's names for the textures no part is taken for his to begin with. His own sounds are heard, too.
- Smooth Rayman has as the original's: a morph between two parts (a temporary copy, never loaded; with a file's pieces: the piece of the part it is nearer to), elements with a see-through texture, sprites,
  Dreamcast levels, 32-bit builds.
- `R2_SKIN_REPORT=FILE` in the environment writes a line per part when it is first drawn: points and triangles
  before and after, textures. `python3 tools/smooth_check.py` checks the copies without the game (closed, original
  points kept, limits) and which objects get one, the skin files and which textures they replace, the poses and the timing of a
  body, and the level reader on damaged files; with the game's folder as its argument also Ly; `python3 tools/arena_skin_check.py`, `tools/rayman3_files_check.py`, `tools/rayman3_skin_check.py` and `tools/rayman3_character_check.py` the converters without the disc or the game, `python3 tools/skin_screen_check.py` the select screen,
  and the keys and gamepad buttons it is steered with.

## Dreamcast render effects

Decided 12.12.2026, not built: the Dreamcast's fog, sprites, volume shadows and bump pass on the OpenGL
driver, started by the script calls the Dreamcast added. Continues after the cleanup.

## Sound

The original's `SND` module with its two drivers linked in: the sample mixer `WAVMWBVR.dll/` in C (the
original's assembler is gone) and the ADPCM decoder `APMmxBVR.dll/` for music and voices, both checked
against the original drivers' output. One output: SDL. The original's timer thread is a thread woken by
the audio device: SDL's callback only wakes it and never mixes itself, because the mixer calls back into
the game's sound module and takes its lock, which must not hold up the audio device's thread. How the
original's drivers work: [history/SOUND.md](history/SOUND.md).

## User folder

`ubi.ini`, options and saves are kept per user: Windows `Documents\UbiSoft\Rayman 2`, Linux the XDG
folders under `UbiSoft/Rayman 2`, macOS `~/Library/Application Support/UbiSoft/Rayman 2`. A `portable.txt` in the game folder keeps them there;
`RAYMAN2_USER_DIR` names any other folder. On the first start the game folder's files are copied once.

## Startup errors

Every step that can fail at the start shows its reason, writes it to a log in the user folder's `logs`,
and ends with an exit code of its own (`GAM/GAM_errlog.h`). A crash writes its place and call stack to the
log; the next start offers to open a GitHub report.

## Gamepad layout

The standard layout follows the Rayman 3 Xbox version's (README, "Controls"). **Pad customisation:** the
original control page shows and changes the gamepad's buttons while a gamepad is used, and on its Keyboard page the keys
of the same actions: the first key of each action's entries (`gs_a_stKeyBind`), never one another entry tests. Rumble carries the
Dreamcast's script calls over to the PC's matching behaviours.

## Advanced settings and Dreamcast levels

"Port Options" takes the place of the main menu's website entry (`GAM/GAM_advset.c`): the original menu's
own objects, filled with the fork's rows (`gs_a_stSettings`), on the pages Display, Graphics and Modern
graphics; a page can open another (Display: Rounder shapes). A page holds at most 7 entries. What a build can never do is not on its page; what cannot be used now
is inactive, a page's entry while none of its own can be used.

F2 or the gamepad's right stick (`GAM/GAM_look.c`) shows the original look and the player's own in turn. While the original look is on,
`fn_lReadSetting` answers the original's value for the rows in `gs_a_hLookSettings`, and the skin is the
original; ubi.ini is not written, so the player's settings come back with the next press, when a page of
Port Options opens, and at the next start. A new row that changes the look belongs in that list, unless
Modern graphics switches it off anyway. The key and the gamepad's button are read beside the entry actions
(`IPT_fn_bPollLookButton`), since the game's data has none for them; ubi.ini keeps them as `KeySwitchLook` and `PadSwitchLook`. Its entry is
on the pad page's second page (`gs_stPadNext`, opened by the first's last line; its own last line opens the first), since a page holds seven; a button an
action has is passed over.

## Dreamcast loading

Reads the levels of the player's own Dreamcast disc (`DCDATA/`), option `R2_DREAMCAST_LEVELS`: the menu and
every level load, in 32- and 64-bit builds, with their sound and saves. The
data's structures are walked and rebuilt as the PC's (`GAM/Specif/DC*.c`). Then there are two ways on:
- Without native objects (32-bit, no `RAYMAN2_WIDE_LEVELS`): the pointer slots are relocated, the engine uses the images.
- With them (every 64-bit build): the images stay at the console's addresses and become blocks of the wide loader
  (`SNA_fn_bWideAddImage`), the PC level's roots are replaced by the headers' (`GAM_fn_vWideSetRoot`), then the level's objects
  are built and its globals filled as for a PC level. What the headers do not give (the letters, the shadow) stays the PC level's.

**Saves** (1.1.2027): the menu's memory card pages work with one card in port 1 that is always there and has room
(`GAM/Specif/DCScript.c`; state 1, with -4 the menu asks which save to replace). Saves are in `SaveGame/Dreamcast`, options and
save names in `Options/Dreamcast.cfg`: the PC game's are not touched. The console's new game function takes its kind (1 a new
save, 2 in place of one, 3 without), not a slot as the PC's. The rows 129 to 132 and 374 to 376 are the Jump Pack (rumble), not
the card: the options page switches it. Driven by input: two new games with names, one replaced, loaded.

Sound (`SND/Specif/DCBnk.c`): a level uses bank 0 and one of its own. A bank of the disc has the PC bank file's events, resources
and arrays, so it becomes that file's image in memory, its samples decoded from the console's ADPCM, and the engine's bank loader
takes it. The disc's banks are numbered from 0x1000 on. The music plays from the PC's files, which are the same pieces; the parts
only the disc has are read from there.

## Releases

Version tags `vX.Y.Z`, notes from `CHANGELOG.md`. The packages hold the engine only, never game data.
Windows: a zip per architecture (`tools/win/package.py`). Linux: AppImage, tarball and `.deb` made by
`tools/linux/package.sh` in the workflow, Arch packages from `tools/linux/PKGBUILD`.

## Open decisions

- Big-endian data (Wii U): swap at load time or convert offline.
- Loading without stutter (ROADMAP): which loads happen while the picture runs, and which of them can leave the
  main thread. To measure with slowed file reads before anything is built.
- License: none so far, as the decompilation.
- Physically based lighting's defaults, now that the extras have menu entries.
