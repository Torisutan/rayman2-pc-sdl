#!/usr/bin/env python3
"""Check GAM/Specif/DCLoad.c and GAM/Specif/DCWalk.c (the Dreamcast level walk, RAYMAN2_DREAMCAST_LEVELS)
on levels of a Dreamcast data folder: the pointer slots the C walk finds in the fix and level images
must be exactly the dwords whose value lies in one of the images (fix, level, texts), no pointer
field may hold a value outside them, and after relocation every slot must point at the byte its
console address named, every other dword unchanged.

  python tools/dc_walk_check.py DCDATA [LEVEL ...]          MSVC 5.0 (paths from local.json)
  python3 tools/dc_walk_check.py DCDATA [LEVEL ...] --gcc   gcc -m32 (Linux)

LEVEL defaults to MENU and MORB_00 (the levels whose structures the walk covers completely so
far; docs/PLAN.md "Advanced settings and Dreamcast levels"). DCDATA is the folder of the player's
own Dreamcast disc; nothing of it is written. Exit code 0 when every level passes. Run the
MSVC 5.0 build outside a VS shell.
"""
import argparse
import os
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build  # noqa: E402

SRC = os.path.join(build.ROOT, "tools", "dc_walk_check")
GAM_C = [os.path.join(build.EXE_DIR, "src", "GAM", "Specif", n) for n in ("DCLoad.c", "DCWalk.c")]
OUT = os.path.join(build.BUILD, "dc_walk_check")


def run(cmd, env=None):
    p = subprocess.run(cmd, cwd=OUT, env=env, capture_output=True, text=True, errors="replace")
    if p.returncode:
        print(" ".join(cmd))
        print((p.stdout + p.stderr).strip()[-3000:])
        sys.exit("build failed")


def build_vc5(a):
    env = build.env(a, "vc5sp3")
    cl = build.cl_exe(a, "vc5sp3")
    base = ["/nologo", "/c", "/O2", "/W3", "/I" + build.INC, "/DRAYMAN2_DREAMCAST_LEVELS"]
    objs = []
    for src in GAM_C + [os.path.join(SRC, "check.c")]:
        obj = os.path.splitext(os.path.basename(src))[0] + ".obj"
        run([cl] + base + ["/Fo" + obj, src], env)
        objs.append(obj)
    exe = os.path.join(OUT, "dc_walk_check.exe")
    run([os.path.join(a.vc5, "bin", "link.exe"), "/NOLOGO", "/OUT:" + exe] + objs, env)
    return exe


def build_gcc():
    exe = os.path.join(OUT, "dc_walk_check")
    run(["gcc", "-m32", "-O2", "-Wall", "-I" + build.INC, "-DRAYMAN2_DREAMCAST_LEVELS", "-o", exe,
         os.path.join(SRC, "check.c")] + GAM_C)
    return exe


def in_range(images):
    """Per image, the addresses of the dwords whose value is in one of the images."""
    def inside(v):
        return any(base <= v < base + len(data) for base, data in images)
    out = []
    for base, data in images:
        out.append({base + o for o in range(0, len(data) - 3, 4)
                    if inside(struct.unpack_from("<I", data, o)[0])})
    return out


def check_level(exe, d, level, language):
    p = subprocess.run([exe, d, level, language], capture_output=True, text=True)
    images, slots, walk, reloc = {}, [set(), set(), set()], None, None
    for line in p.stdout.splitlines():
        f = line.split()
        if f[0] == "I":
            images[int(f[1])] = (int(f[2], 16), int(f[3]))
        elif f[0] == "S":
            slots[int(f[1])].add(int(f[2], 16))
        elif f[0] == "W":
            walk = tuple(int(x) for x in f[1:])
        elif f[0] == "R":
            reloc = tuple(int(x) for x in f[1:])
        else:
            print("%s: %s" % (level, line))
    if walk is None or reloc is None or len(images) != 3:
        print("%s: C exit %d, incomplete output" % (level, p.returncode))
        return False
    paths = (os.path.join(d, "FIX.DAT"), os.path.join(d, level, level + ".DAT"),
             os.path.join(d, "TEXTS", language + ".LNG"))
    data = [open(x, "rb").read() for x in paths]
    want = in_range([(images[i][0], data[i]) for i in range(3)])
    ok = walk[1] == 0 and walk[2] == 0 and reloc[1] == 0 and p.returncode == 0
    parts = []
    for i, name in ((0, "fix"), (1, "level")):
        missing, extra = want[i] - slots[i], slots[i] - want[i]
        ok = ok and not missing and not extra
        parts.append("%s %d / %d%s" % (name, len(slots[i] & want[i]), len(want[i]),
                                       " (%d not reached, %d outside)" % (len(missing), len(extra))
                                       if missing or extra else ""))
    print("%s: %s; texts %d slots; %d anomalies, %d unaligned; relocated %d, %d wrong: %s"
          % (level, ", ".join(parts), len(slots[2]), walk[1], walk[2], reloc[0], reloc[1],
             "ok" if ok else "FAILED"))
    return ok


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    build.add_path_args(ap)
    ap.add_argument("dcdata")
    ap.add_argument("levels", nargs="*", default=["MENU", "MORB_00"])
    ap.add_argument("--language", default="ENGLISH")
    ap.add_argument("--gcc", action="store_true", help="gcc -m32 (Linux)")
    a = ap.parse_args()
    os.makedirs(OUT, exist_ok=True)
    exe = build_gcc() if a.gcc else build_vc5(build.resolve_paths(a, need=("vc5",)))
    results = [check_level(exe, a.dcdata, lv, a.language) for lv in a.levels]
    sys.exit(0 if all(results) else 1)


if __name__ == "__main__":
    main()
