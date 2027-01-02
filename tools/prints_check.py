#!/usr/bin/env python3
"""Check GLM_prints.c (the footprints) on made-up ground and steps, and the feet of skins with a body (GLI/GLI_skinfeet.c).

  python3 tools/prints_check.py [CMAKE_BUILD_DIR [GAME] [SKIN.r2skin ...]]      default build/fp: its compile flags are used

Needs no game data. With the folder GAME of a game also Ly walks over the made-up ground, and each skin file. Exit code 0 when every check passes."""
import json
import os
import shlex
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PRINTS_C = os.path.join(ROOT, "GliModern", "src", "GLM_prints.c")
CHECK_C = os.path.join(ROOT, "tools", "prints_check", "check.c")
BODIES_C = os.path.join(ROOT, "tools", "prints_check", "bodies.c")
GLI = os.path.join(ROOT, "Rayman2.exe", "src", "GLI")
BODY_SOURCES = ["GLI_skinfeet.c", "GLI_skinbody.c", "GLI_skinfile.c", "GLI_smooth.c", "GLI_raymoves.c", "GLI_bodymoves.c", "GLI_levelfile.c", "GLI_ly.c",
                "GLI_lymoves.c"]


def main():
    build = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.join(ROOT, "build", "fp")
    lines = subprocess.run(["ninja", "-C", build, "-t", "compdb"], capture_output=True, text=True, check=True).stdout
    entry = next(e for e in json.loads(lines[lines.index("["):]) if e["file"].endswith("GLM_prints.c") and " -c " in e["command"])
    words = shlex.split(entry["command"])
    flags = [w for i, w in enumerate(words) if w.startswith(("-I", "-D", "-std", "-arch", "-isystem", "-include")) or words[i - 1] in ("-arch", "-include", "-isystem")]
    out = os.path.join(ROOT, "build", "prints_check")
    os.makedirs(out, exist_ok=True)
    libs = subprocess.run(["pkg-config", "--libs", "sdl3"], capture_output=True, text=True).stdout.split() or ["-L/opt/homebrew/lib", "-lSDL3"]
    env = {k: v for k, v in os.environ.items() if k not in ("R2_PRINTS", "R2_PRINTS_LOG")}

    def make(name, sources):
        exe = os.path.join(out, name)
        subprocess.run([words[0], *flags, "-I" + os.path.dirname(PRINTS_C), "-g", "-O1", "-fsanitize=address,undefined", *sources, "-o", exe, *libs, "-lm"], check=True,
                       cwd=entry["directory"])
        return exe

    bodies = make("bodies", [BODIES_C, *(os.path.join(GLI, source) for source in BODY_SOURCES)])
    runs = [[make("prints_check", [CHECK_C])], [bodies]]
    if len(sys.argv) > 2 and os.path.isdir(sys.argv[2]):
        world = os.path.join(sys.argv[2], "Data", "World")
        runs.append([bodies, "poses", os.path.join(world, "Levels"), os.path.join(world, "Sound")])
    skins = [a for a in sys.argv[2:] if a.lower().endswith(".r2skin")]
    if skins:
        runs.append([bodies, *skins])
    sys.exit(max(1 if subprocess.run(run, env=env).returncode else 0 for run in runs))


if __name__ == "__main__":
    main()
