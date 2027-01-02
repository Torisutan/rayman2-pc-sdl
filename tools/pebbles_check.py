#!/usr/bin/env python3
"""Check GLM_pebbles.c (the stones on river beds), GLM_fish.c (the fish over them), GLM_spray.c (the spray at waterfalls) and GLM_wet.c (the
wet actor and what drips from it), with GLM_under.c (the camera under water) on made-up beds, water and falls.

  python3 tools/pebbles_check.py [CMAKE_BUILD_DIR]      default build/fp: its compile flags are used

Needs no game data. Exit code 0 when every check passes."""
import json
import os
import shlex
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCES = os.path.join(ROOT, "GliModern", "src")
CHECKS = ("check", "fish", "spray", "wet")


def main():
    build = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.join(ROOT, "build", "fp")
    lines = subprocess.run(["ninja", "-C", build, "-t", "compdb"], capture_output=True, text=True, check=True).stdout
    entry = next(e for e in json.loads(lines[lines.index("["):]) if e["file"].endswith("GLM_pebbles.c") and " -c " in e["command"])
    words = shlex.split(entry["command"])
    flags = [w for i, w in enumerate(words) if w.startswith(("-I", "-D", "-std", "-arch", "-isystem", "-include")) or words[i - 1] in ("-arch", "-include", "-isystem")]
    out = os.path.join(ROOT, "build", "pebbles_check")
    os.makedirs(out, exist_ok=True)
    libs = subprocess.run(["pkg-config", "--libs", "sdl3"], capture_output=True, text=True).stdout.split() or ["-L/opt/homebrew/lib", "-lSDL3"]
    env = {k: v for k, v in os.environ.items() if k not in ("R2_UNDER", "R2_PEBBLES", "R2_FISH", "R2_SPRAY", "R2_WET")}
    failed = 0
    for check in CHECKS:
        exe = os.path.join(out, check)
        source = os.path.join(ROOT, "tools", "pebbles_check", check + ".c")
        subprocess.run([words[0], *flags, "-I" + SOURCES, "-g", "-fsanitize=address,undefined", source, "-o", exe, *libs, "-lm"], check=True, cwd=entry["directory"])
        failed += subprocess.run([exe], env=env).returncode != 0
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
