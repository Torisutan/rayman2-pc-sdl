rayman2-pc-sdl {version} - modern Rayman2.exe (SDL3, OpenGL 3.3), {bits}
https://github.com/Torisutan/rayman2-pc-sdl

A drop-in replacement for the game's Rayman2.exe, built with current MSVC from the decompiled
engine: no copy protection, DPI aware, widescreen (Hor+ 3D view, 4:3 menus, HUD at the screen
edges), high resolutions, faster loading, original engine crashes fixed, gamepad support, OpenGL 3.3
renderer. No game data is included: you need your own copy of the game (GOG release).

Install
1. Back up the Rayman2.exe in your game folder.
2. Copy Rayman2.exe, SDL3.dll and the DLL folder (GliGL3vf.dll) into the game folder.
3. Start it. If Windows reports VCRUNTIME140.dll missing, install the Microsoft Visual C++
   Redistributable for Visual Studio 2015-2022, {redist} version.
Started outside a game folder, it asks for the installed game folder once (a folder dialog) and
remembers it. RecompLauncher installs it from the repository and passes the folder itself.

Renderer: while DLL\GliGL3vf.dll is in the game folder (or beside the exe), the game uses
OpenGL 3.3 (it sets GLI_DllFile=GliGL3 in ubi.ini at start). {renderer}
The display mode comes from GLI_Mode.

Settings and saves: Documents\UbiSoft\Rayman 2. The first start copies the game folder's ubi.ini,
options and saves there once. An empty file named portable.txt in the game folder keeps them in
the game folder instead.

Gamepad (Xbox layout): A jump, X shoot, Y or LB+RB look, LB/RB and right stick camera, RT strafe,
Start menu, d-pad or left stick move; menus A confirm, B back.

Known limitations: see CHANGELOG.md in the repository. Report problems on GitHub.

Rayman is a trademark of Ubisoft. This project is not affiliated with or endorsed by Ubisoft.
