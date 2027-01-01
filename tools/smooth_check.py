#!/usr/bin/env python3
"""Check GLI/GLI_smooth.c (the rounder copy of a body part), GLI/GLI_ball.c (a ball for a flat picture of one)
and GLI/GLI_skins.c (which objects get one)
on small shapes, without the game:
builds tools/smooth_check/check.c with the address and undefined-behaviour sanitizers and runs it.

  python3 tools/smooth_check.py           macOS or Linux; needs cc (clang or gcc) and SDL3 with pkg-config

Exit code 0 when every check holds.
"""
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE_DIR = os.path.join(ROOT, "Rayman2.exe")
OUT = os.path.join(ROOT, "build", "smooth_check")


def main():
    os.makedirs(OUT, exist_ok=True)
    exe = os.path.join(OUT, "smooth_check")
    sdl = subprocess.run(["pkg-config", "--cflags", "--libs", "sdl3"], capture_output=True, text=True, check=True).stdout.split()
    built = subprocess.run(["cc", "-g", "-O1", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                            "-I" + os.path.join(EXE_DIR, "include"), "-D__cdecl=", "-DRAYMAN2_WIDE_LEVELS", "-o", exe,
                            os.path.join(ROOT, "tools", "smooth_check", "check.c"),
                            os.path.join(EXE_DIR, "src", "GLI", "GLI_smooth.c"),
                            os.path.join(EXE_DIR, "src", "GLI", "GLI_ball.c"),
                            os.path.join(EXE_DIR, "src", "GLI", "GLI_skins.c"), "-lm"] + sdl,
                           capture_output=True, text=True, errors="replace")
    if built.returncode:
        print(built.stderr.strip()[-3000:])
        sys.exit("build failed")
    sys.exit(subprocess.run([exe]).returncode)


if __name__ == "__main__":
    main()
