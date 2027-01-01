#!/usr/bin/env python3
"""Check the change between fullscreen and a window (GliShared/src/device/GLI_fn_bSetFullscreenMode.c) without the
game and without a screen: builds tools/window_check/check.c, which stands in for SDL's window, with the address and
undefined-behaviour sanitizers and runs it.

  python3 tools/window_check.py           macOS or Linux; needs cc (clang or gcc) and SDL3's headers with pkg-config

Exit code 0 when every check holds.
"""
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE_INCLUDE = os.path.join(ROOT, "Rayman2.exe", "include")
OUT = os.path.join(ROOT, "build", "window_check")


def main():
    os.makedirs(OUT, exist_ok=True)
    exe = os.path.join(OUT, "check")
    sdl = subprocess.run(["pkg-config", "--cflags", "sdl3"], capture_output=True, text=True, check=True).stdout.split()
    built = subprocess.run(["cc", "-g", "-O1", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                            "-I" + os.path.join(ROOT, "GliShared", "include"), "-I" + EXE_INCLUDE,
                            "-include", os.path.join(EXE_INCLUDE, "Linux_Precomp.h"), "-fcommon", "-DLINUX", "-DWIDE_POINTERS",
                            "-o", exe, os.path.join(ROOT, "tools", "window_check", "check.c"),
                            os.path.join(ROOT, "GliShared", "src", "device", "GLI_fn_bSetFullscreenMode.c")] + sdl,
                           capture_output=True, text=True, errors="replace")
    if built.returncode:
        print(built.stderr.strip()[-3000:])
        sys.exit("build failed")
    sys.exit(subprocess.run([exe]).returncode)


if __name__ == "__main__":
    main()
