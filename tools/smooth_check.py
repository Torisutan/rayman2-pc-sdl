#!/usr/bin/env python3
"""Check GLI/GLI_smooth.c (the rounder copy of a body part), GLI/GLI_ball.c (a ball for a flat picture
of one), GLI/GLI_skins.c (which objects get one, and which textures a skin file's replace), GLI/GLI_skinfile.c (skin files, whole and damaged), GLI/GLI_skinbody.c (a body
in its own moves) and HIE/HieSkin.c (when the body is drawn in the main actor's place) on small shapes, a file
made here with tools/skin_pack.py and others made in check.c, and GLI/GLI_levelfile.c, GLI_raymoves.c and GLI_bodymoves.c
(Rayman's moves for any body), without the game: builds tools/smooth_check/check.c, worn.c and poses.c with the address and
undefined-behaviour sanitizers and runs them.

  python3 tools/smooth_check.py           macOS or Linux; needs cc (clang or gcc) and SDL3 with pkg-config
  python3 tools/smooth_check.py GAME      also makes Ly and the pirate (GLI/GLI_actor.c) from the levels of the game in the folder GAME, and has her and
                                          a made-up body do as Rayman does
  python3 tools/smooth_check.py GAME SKIN...   and these skin files with a body

Exit code 0 when every check holds.
"""
import json
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib

import skin_pack

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE_DIR = os.path.join(ROOT, "Rayman2.exe")
OUT = os.path.join(ROOT, "build", "smooth_check")


def write_png(path, color, rows):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    head = struct.pack(">IIBBBBB", 8, 8, 8, color, 0, 0, 0)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", head) + chunk(b"IDAT", zlib.compress(b"".join(rows))) + chunk(b"IEND", b""))


def filtered(kind, color):
    """A row of one colour below a row of the same, in one of PNG's filters."""
    first = color if kind == 1 else bytes(c - c // 2 for c in color) if kind == 3 else bytes(4)
    rest = bytes(4)
    return bytes([kind]) + first + rest * 7


def make_skins(folder):
    """A skin with two textures (check.c says which) and a damaged one in the folder's Skins."""
    source, skins = os.path.join(folder, "source"), os.path.join(folder, "Skins")
    os.makedirs(source)
    os.makedirs(skins)
    with open(os.path.join(source, "skin.json"), "w") as f:
        json.dump({"name": "TEST", "glows": ["ray_oeildub"],
                   "entries": [{"name": "TEST", "shape": "original"}, {"name": "TEST SMOOTH", "shape": "smooth"}]}, f)
    red, blue = b"\xff\0\0\xff", b"\0\0\xff\xff"
    write_png(os.path.join(source, "ray_oeildub.png"), 2, [b"\0" + b"\xff\xff\0" * 8] * 8)
    write_png(os.path.join(source, "ray_rt_corp02.png"), 6,
              [b"\0" + red * 8] + [filtered(2, red), filtered(3, red), filtered(4, red)] + [b"\0" + blue * 8, filtered(1, blue), filtered(2, blue), filtered(4, blue)])
    size, _, rows = skin_pack.read_png(os.path.join(source, "ray_rt_corp02.png"))
    if size != 8 or rows != [red * 8] * 4 + [blue * 8] * 4:
        sys.exit("skin_pack.py reads a PNG's rows wrong")
    data = skin_pack.pack(source)
    for name, body in (("test", data), ("damaged", data[:-4]), ("mended", data[:-4])):
        with open(os.path.join(skins, name + ".r2skin"), "wb") as f:
            f.write(body)
    # beside the program (its folder is emptied first): "test" again, which the user folder's replaces, and "mended",
    # which that one does not, as it is damaged
    os.remove(os.path.join(source, "ray_rt_corp02.png"))
    beside = os.path.join(OUT, "Skins")
    shutil.rmtree(beside, ignore_errors=True)
    os.makedirs(beside)
    for name in ("TEST", "mended"):
        with open(os.path.join(beside, name + ".r2skin"), "wb") as f:
            f.write(skin_pack.pack(source))
    return os.path.join(skins, "test.r2skin")


def build(name, sources, options, sdl):
    exe = os.path.join(OUT, name)
    built = subprocess.run(["cc", "-g", "-O1", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                            "-I" + os.path.join(EXE_DIR, "include"), "-DRAYMAN2_WIDE_LEVELS"] + options
                           + ["-o", exe, os.path.join(ROOT, "tools", "smooth_check", name + ".c")]
                           + [os.path.join(EXE_DIR, "src", "GLI", source) for source in sources] + ["-lm"] + sdl,
                           capture_output=True, text=True, errors="replace")
    if built.returncode:
        print(built.stderr.strip()[-3000:])
        sys.exit("build failed")
    return exe


def main():
    os.makedirs(OUT, exist_ok=True)
    sdl = subprocess.run(["pkg-config", "--cflags", "--libs", "sdl3"], capture_output=True, text=True, check=True).stdout.split()
    check = build("check", ["GLI_smooth.c", "GLI_ball.c", "GLI_skinfile.c", "GLI_skinbody.c", "GLI_skins.c", "GLI_raymoves.c", "GLI_bodymoves.c", "GLI_levelfile.c"], ["-D__cdecl=", "-DRAYMAN2_DREAMCAST_LEVELS"], sdl)
    worn = build("worn", [], ["-I" + os.path.join(ROOT, "GliShared", "include"), "-include",
                              os.path.join(EXE_DIR, "include", "Linux_Precomp.h"), "-fcommon", "-DLINUX", "-DWIDE_POINTERS"], sdl)
    poses = build("poses", ["GLI_levelfile.c", "GLI_bodymoves.c", "GLI_raymoves.c", "GLI_actor.c", "GLI_actormoves.c", "GLI_lymoves.c", "GLI_ly.c", "GLI_spyglass.c", "GLI_skinfile.c", "GLI_smooth.c"], ["-D__cdecl="], sdl)
    world = [os.path.join(sys.argv[1], "Data", "World", name) for name in ("Levels", "Sound")] if len(sys.argv) > 1 else []
    shutil.rmtree(os.path.join(OUT, "Skins"), ignore_errors=True)   # the program looks beside itself, too
    failed = subprocess.run([worn]).returncode
    with tempfile.TemporaryDirectory() as folder:
        failed |= subprocess.run([check, folder]).returncode
    with tempfile.TemporaryDirectory() as folder:
        failed |= subprocess.run([check, folder, make_skins(folder)]).returncode
    with tempfile.TemporaryDirectory() as folder:
        failed |= subprocess.run([poses, folder]).returncode       # without Rayman's moves, which are looked for once
    if world:
        with tempfile.TemporaryDirectory() as folder:
            failed |= subprocess.run([poses, folder] + world + sys.argv[2:]).returncode
    sys.exit(failed != 0)


if __name__ == "__main__":
    main()
