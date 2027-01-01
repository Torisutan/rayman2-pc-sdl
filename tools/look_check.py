#!/usr/bin/env python3
"""Check the key between the original look and the player's own (GAM/GAM_look.c and GAM_fn_bSwitchLook in
GAM/GAM_advset.c: what is switched, what ubi.ini keeps, the Port Options pages, the message) without the game:
builds tools/look_check/check.c with the address and undefined-behaviour sanitizers and runs it.

  python3 tools/look_check.py      macOS or Linux; needs cc (clang or gcc) and SDL3 with pkg-config

Exit code 0 when every check holds.
"""
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE_DIR = os.path.join(ROOT, "Rayman2.exe")
OUT = os.path.join(ROOT, "build", "look_check")
SOURCES = ["GAM/GAM_look.c", "GAM/GAM_advset.c", "GAM/GAM_characters.c", "GLI/DevQual.c"]
DEFINES = ["LINUX", "WIDE_POINTERS", "RAYMAN2_WIDE_LEVELS", "RAYMAN2_MODERN", "USE_GLI_VK"]


def main():
    os.makedirs(OUT, exist_ok=True)
    exe = os.path.join(OUT, "check")
    sdl = subprocess.run(["pkg-config", "--cflags", "--libs", "sdl3"], capture_output=True, text=True, check=True).stdout.split()
    built = subprocess.run(["cc", "-g", "-O1", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                            "-I" + os.path.join(EXE_DIR, "include"), "-include", os.path.join(EXE_DIR, "include", "Linux_Precomp.h"),
                            "-fcommon"] + ["-D" + name for name in DEFINES]
                           + ["-o", exe, os.path.join(ROOT, "tools", "look_check", "check.c")]
                           + [os.path.join(EXE_DIR, "src", source) for source in SOURCES] + ["-lm"] + sdl,
                           capture_output=True, text=True, errors="replace")
    if built.returncode:
        print(built.stderr.strip()[-3000:])
        sys.exit("build failed")
    sys.exit(subprocess.run([exe]).returncode)


if __name__ == "__main__":
    main()
