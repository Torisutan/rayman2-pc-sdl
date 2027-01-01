#!/usr/bin/env python3
"""Check GLM_prints.c (the footprints) on made-up ground and steps.

  python3 tools/prints_check.py [CMAKE_BUILD_DIR]      default build/fp: its compile flags are used

Needs no game data. Exit code 0 when every check passes."""
import json
import os
import shlex
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PRINTS_C = os.path.join(ROOT, "GliModern", "src", "GLM_prints.c")
CHECK_C = os.path.join(ROOT, "tools", "prints_check", "check.c")


def main():
    build = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.join(ROOT, "build", "fp")
    lines = subprocess.run(["ninja", "-C", build, "-t", "compdb"], capture_output=True, text=True, check=True).stdout
    entry = next(e for e in json.loads(lines[lines.index("["):]) if e["file"].endswith("GLM_prints.c") and " -c " in e["command"])
    words = shlex.split(entry["command"])
    flags = [w for i, w in enumerate(words) if w.startswith(("-I", "-D", "-std", "-arch", "-isystem", "-include")) or words[i - 1] in ("-arch", "-include", "-isystem")]
    out = os.path.join(ROOT, "build", "prints_check")
    os.makedirs(out, exist_ok=True)
    exe = os.path.join(out, "prints_check")
    libs = subprocess.run(["pkg-config", "--libs", "sdl3"], capture_output=True, text=True).stdout.split() or ["-L/opt/homebrew/lib", "-lSDL3"]
    subprocess.run([words[0], *flags, "-I" + os.path.dirname(PRINTS_C), "-g", "-fsanitize=address,undefined", CHECK_C, "-o", exe, *libs], check=True, cwd=entry["directory"])
    env = {k: v for k, v in os.environ.items() if k not in ("R2_PRINTS", "R2_PRINTS_LOG")}
    sys.exit(1 if subprocess.run([exe], env=env).returncode else 0)


if __name__ == "__main__":
    main()
