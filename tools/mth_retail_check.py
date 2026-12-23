#!/usr/bin/env python3
"""Compare the position arithmetic of modern compilers with the retail compiler's, function by function.

Builds tools/mth_retail_check/check.c with the real POS/Position.c once per configuration (compiler
and flags), runs every build over the same inputs and compares each result with the MSVC 5.0 build
(x87 asm branch of MTH: the retail arithmetic for every function whose bytes match the retail exe,
verdict EXACT in Rayman2.exe/status.json). Per function and configuration it prints the records that
are bit-identical, the ulp histogram of the others (largest ulp over a record's words) and the worst
record.

  python tools/mth_retail_check.py                 all configurations (MSVC 5.0 from local.json,
                                                   current MSVC and clang-cl from Visual Studio,
                                                   gcc in WSL)
  python tools/mth_retail_check.py --configs vc5,msvc-sse2
  python tools/mth_retail_check.py --count 2000    records per function (default 20000)

Inputs: edge cases and a seeded random set per function (same file for every build). Run outside a
VS developer shell (the MSVC 5.0 build sets its own environment, as tools/build.py).
"""
import argparse
import json
import math
import os
import random
import shutil
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build  # noqa: E402

SRC = os.path.join(build.ROOT, "tools", "mth_retail_check")
POSITION_C = os.path.join(build.EXE_DIR, "src", "POS", "Position.c")
# the C branch's matrix product (MTH_C_DEV calls it out of line; unused by the asm branch)
MTH_DEBUG_C = os.path.join(build.EXE_DIR, "src", "MTH", "MTH_Debug.c")
OUT = os.path.join(build.BUILD, "mth_retail_check")
VSWHERE = r"C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe"
CLANG_CL = r"C:\Program Files\LLVM\bin\clang-cl.exe"

POS_WORDS = 22
# (name, input words, result words, functions whose bytes it runs); order as g_a_stForm in check.c
FORMS = [
    ("POS_fn_vNormalizeMatrix", POS_WORDS, POS_WORDS, ["POS_fn_vNormalizeMatrix"]),
    ("MEC_fn_vCorrectMatrix", POS_WORDS + 3, POS_WORDS, ["POS_fn_vNormalizeMatrix", "POS_fn_vSetScaleMatrix"]),
    ("POS_fn_vQuatToMat", 4, 9, ["POS_fn_vQuatToMat"]),
    ("POS_fn_vInvertMatrix", POS_WORDS, POS_WORDS, ["POS_fn_vInvertMatrix", "POS_fn_vInvertIsoMatrix"]),
    ("POS_fn_vInvertIsoMatrix", POS_WORDS, POS_WORDS, ["POS_fn_vInvertIsoMatrix"]),
    ("POS_fn_vMulMatrixMatrix", 2 * POS_WORDS, POS_WORDS, ["POS_fn_vMulMatrixMatrix"]),
    ("POS_fn_vMulMatrixVertex", POS_WORDS + 3, 3, ["POS_fn_vMulMatrixVertex"]),
    ("POS_fn_vRotatePositionAroundAxisNoTranslation", POS_WORDS + 4, POS_WORDS,
     ["POS_fn_vRotatePositionAroundAxisNoTranslation", "POS_fn_vNormalizeMatrix"]),
    ("POS_fn_xGetMaxScale", POS_WORDS, 1, ["POS_fn_xGetMaxScale"]),
]

# The engine's flags per toolchain (tu.json base flags; CMakeLists.txt for the modern builds)
MSVC_FLAGS = ["/nologo", "/O2", "/Gy", "/Dinline=__inline", "/DRAYMAN2_STANDALONE", "/DWIN32",
              "/D_CRT_SECURE_NO_WARNINGS", "/DNO_STRICT", "/I" + build.INC]
GCC_FLAGS = ["-O2", "-fno-strict-aliasing", "-fwrapv", "-std=gnu17", "-Dinline=__inline",
             "-DRAYMAN2_STANDALONE", "-DLINUX", "-Wno-error=incompatible-pointer-types",
             "-Wno-error=implicit-function-declaration", "-Wno-error=int-conversion", "-w"]

# name: (toolchain, extra flags, run arguments). vc5 is the oracle and comes first.
CONFIGS = {
    "vc5": ("vc5", [], ["--pc53"]),
    "msvc-sse2": ("msvc", [], []),                  # build-cmake (/fp:precise, SSE2)
    "msvc-strict": ("msvc", ["/fp:strict"], []),
    "msvc-x87": ("msvc", ["/arch:IA32"], []),       # control word as the C runtime leaves it
    "msvc-x87-pc53": ("msvc", ["/arch:IA32"], ["--pc53"]),
    "msvc-c": ("msvc", ["/DWIN64"], []),            # build-noasm: MTH C branch on x86
    "msvc-c-x87": ("msvc", ["/DWIN64", "/arch:IA32"], ["--pc53"]),
    "clang-cl": ("clang", [], []),                  # build-clang
    "gcc-sse": ("gcc", ["-m32", "-msse2", "-mfpmath=sse", "-ffp-contract=off"], []),  # Linux i686
    "gcc-x64": ("gcc", [], []),                     # Linux x86-64 (C branch)
    "gcc-x87": ("gcc", ["-m32", "-mfpmath=387", "-ffp-contract=off"], []),  # 64-bit mantissa
    "gcc-x87-pc64": ("gcc", ["-m32", "-mfpmath=387", "-mpc64", "-ffp-contract=off"], []),
    "gcc-x87-store": ("gcc", ["-m32", "-mfpmath=387", "-mpc64", "-ffloat-store", "-ffp-contract=off"], []),
}


# ---- inputs -----------------------------------------------------------------------------------

def f32(x):
    return struct.unpack("<f", struct.pack("<f", x))[0]


def bits(x):
    return struct.unpack("<I", struct.pack("<f", x))[0]


def quat_matrix(q):
    """Column-major 3x3 rotation of a unit quaternion (x, y, z, w), in double."""
    x, y, z, w = q
    return [1 - 2 * (y * y + z * z), 2 * (x * y + w * z), 2 * (x * z - w * y),
            2 * (x * y - w * z), 1 - 2 * (x * x + z * z), 2 * (y * z + w * x),
            2 * (x * z + w * y), 2 * (y * z - w * x), 1 - 2 * (x * x + y * y)]


class Inputs:
    def __init__(self, seed):
        self.r = random.Random(seed)

    def quat(self):
        q = [self.r.gauss(0, 1) for _ in range(4)]
        n = math.sqrt(sum(c * c for c in q)) or 1.0
        return [c / n for c in q]

    def drift(self):
        """Relative error a rotation picks up between two corrections."""
        return self.r.choice([0.0, 1e-7, 1e-6, 1e-5, 1e-4, 1e-3, 1e-2])

    def pos(self, types=(3, 4), drift=None):
        t = self.r.choice(types)
        trs = [self.r.uniform(-1, 1) * self.r.choice([1, 10, 100, 1000]) for _ in range(3)]
        if t == 1:
            m = [1, 0, 0, 0, 1, 0, 0, 0, 1]
            trs = [0, 0, 0]
        elif t == 2:
            m = [1, 0, 0, 0, 1, 0, 0, 0, 1]
        else:
            e = self.drift() if drift is None else drift
            m = [c * (1 + self.r.uniform(-e, e)) + self.r.uniform(-e, e) * 0.1 for c in quat_matrix(self.quat())]
        rot = [f32(c) for c in m]
        if t == 4:
            s = [self.r.choice([1.0, self.r.uniform(0.25, 4)]) for _ in range(3)]
            tr = [f32(rot[i] * s[i // 3]) for i in range(9)]
        else:
            tr = list(rot)
        return [t] + [bits(f32(c)) for c in trs] + [bits(c) for c in rot] + [bits(c) for c in tr]

    def edge_pos(self):
        out = []
        perms = [[1, 0, 0, 0, 1, 0, 0, 0, 1], [0, 1, 0, -1, 0, 0, 0, 0, 1], [1, 0, 0, 0, 0, 1, 0, -1, 0],
                 [-1, 0, 0, 0, -1, 0, 0, 0, 1], [0, 0, 1, 1, 0, 0, 0, 1, 0]]
        for t in (1, 2, 3, 4):
            for m in perms:
                out.append([t] + [bits(5.0), bits(-2.5), bits(0.0)] + [bits(float(c)) for c in m] * 2)
        return out

    def vec(self, scale=100.0):
        return [bits(f32(self.r.uniform(-scale, scale))) for _ in range(3)]

    def unit(self):
        q = self.quat()[:3]
        n = math.sqrt(sum(c * c for c in q)) or 1.0
        return [bits(f32(c / n)) for c in q]

    def form(self, name, count):
        recs = []
        if name in ("POS_fn_vNormalizeMatrix", "POS_fn_vInvertMatrix", "POS_fn_vInvertIsoMatrix",
                    "POS_fn_xGetMaxScale"):
            recs += self.edge_pos()
        while len(recs) < count:
            if name == "POS_fn_vNormalizeMatrix":
                recs.append(self.pos((3, 4)))
            elif name == "MEC_fn_vCorrectMatrix":
                s = [1.0, 1.0, 1.0] if self.r.random() < 0.7 else [self.r.uniform(0.25, 4) for _ in range(3)]
                recs.append(self.pos((3, 4)) + [bits(f32(c)) for c in s])
            elif name == "POS_fn_vQuatToMat":
                q = self.quat()
                if self.r.random() < 0.2:
                    q = [c * (1 + self.r.uniform(-1e-3, 1e-3)) for c in q]
                recs.append([bits(f32(c)) for c in q])
            elif name == "POS_fn_vInvertMatrix":
                recs.append(self.pos((1, 2, 3, 4)))
            elif name == "POS_fn_vInvertIsoMatrix":
                recs.append(self.pos((1, 2, 3), drift=self.r.choice([0.0, 1e-6])))
            elif name == "POS_fn_vMulMatrixMatrix":
                recs.append(self.pos((1, 2, 3, 4)) + self.pos((1, 2, 3, 4)))
            elif name == "POS_fn_vMulMatrixVertex":
                recs.append(self.pos((1, 2, 3, 4)) + self.vec())
            elif name == "POS_fn_vRotatePositionAroundAxisNoTranslation":
                a = self.r.choice([self.r.uniform(-math.pi, math.pi), self.r.uniform(-1e-3, 1e-3)])
                recs.append(self.pos((3, 4), drift=0.0) + self.unit() + [bits(f32(a))])
            elif name == "POS_fn_xGetMaxScale":
                recs.append(self.pos((4,)))
        return recs[:count]


def write_inputs(path, count, seed):
    gen = Inputs(seed)
    with open(path, "wb") as f:
        for i, (name, n_in, _, _) in enumerate(FORMS):
            recs = gen.form(name, count)
            f.write(struct.pack("<II", i, len(recs)))
            for r in recs:
                assert len(r) == n_in, name
                f.write(struct.pack("<%dI" % n_in, *r))


def read_results(path):
    data = open(path, "rb").read()
    words = struct.unpack("<%dI" % (len(data) // 4), data)
    res, p = {}, 0
    while p < len(words):
        form, count = words[p], words[p + 1]
        n = FORMS[form][2]
        p += 2
        res[form] = [words[p + i * n:p + (i + 1) * n] for i in range(count)]
        p += count * n
    return res


# ---- builds -----------------------------------------------------------------------------------

def run(cmd, cwd, env=None):
    p = subprocess.run(cmd, cwd=cwd, env=env, capture_output=True, text=True, errors="replace")
    if p.returncode:
        print(" ".join(cmd))
        print((p.stdout + p.stderr).strip()[-3000:])
        sys.exit("build failed")
    return p.stdout


_msvc_env = None


def msvc_env():
    """The x86 environment of the newest Visual Studio (vcvarsall.bat), cached for this run."""
    global _msvc_env
    if _msvc_env is None:
        vs = subprocess.run([VSWHERE, "-latest", "-property", "installationPath"],
                            capture_output=True, text=True).stdout.strip()
        bat = os.path.join(vs, "VC", "Auxiliary", "Build", "vcvarsall.bat")
        out = subprocess.run('"%s" x86 >nul && set' % bat, shell=True, capture_output=True,
                             text=True, errors="replace").stdout
        _msvc_env = dict(line.split("=", 1) for line in out.splitlines() if "=" in line)
    return _msvc_env


def wsl_path(p):
    p = os.path.abspath(p).replace("\\", "/")
    return "/mnt/" + p[0].lower() + p[2:]


def build_config(a, name, out):
    tool, extra, _ = CONFIGS[name]
    os.makedirs(out, exist_ok=True)
    # check.c does the file I/O with the plain C runtime; the engine files (and forms.c, which uses
    # the engine's types) get the engine's flags and, on Linux, its target prefix
    check_c = os.path.join(SRC, "check.c")
    srcs = [os.path.join(SRC, "forms.c"), POSITION_C, MTH_DEBUG_C]
    if tool == "vc5":
        env = build.env(a, "vc5sp3")
        exe = os.path.join(out, "check.exe")
        flags = [f for f in build.load_tus()[1] if f != "/c"]
        run([build.cl_exe(a, "vc5sp3")] + flags + extra + [check_c] + srcs + ["/Fe" + exe], out, env)
    elif tool in ("msvc", "clang"):
        exe = os.path.join(out, "check.exe")
        env = msvc_env()
        cl = CLANG_CL if tool == "clang" else shutil.which("cl.exe", path=env.get("Path", env.get("PATH")))
        target = ["--target=i686-pc-windows-msvc", "-Wno-everything"] if tool == "clang" else []
        run([cl] + target + MSVC_FLAGS + extra + [check_c] + srcs + ["/Fe" + exe], out, env)
    else:
        exe = os.path.join(out, "check")
        obj = wsl_path(os.path.join(out, "check.o"))
        run(["wsl", "-e", "gcc"] + GCC_FLAGS + extra + ["-c", "-o", obj, wsl_path(check_c)], out)
        cmd = ["gcc"] + GCC_FLAGS + extra + ["-include", wsl_path(os.path.join(build.INC, "Linux_Precomp.h")),
                                             "-I" + wsl_path(build.INC), "-o", wsl_path(exe), obj]
        run(["wsl", "-e"] + cmd + [wsl_path(s) for s in srcs] + ["-lm"], out)
    return exe


def run_config(name, exe, inputs, result):
    args = CONFIGS[name][2]
    if exe.endswith(".exe"):
        cmd = [exe, inputs, result] + args
    else:
        cmd = ["wsl", "-e", wsl_path(exe), wsl_path(inputs), wsl_path(result)] + args
    p = subprocess.run(cmd, capture_output=True, text=True, errors="replace")
    if p.returncode:
        sys.exit("%s: %s" % (name, (p.stdout + p.stderr).strip()))
    return p.stdout.strip()


# ---- comparison -------------------------------------------------------------------------------

def ordered(u):
    return -(u & 0x7FFFFFFF) if u & 0x80000000 else u


def ulp(a, b):
    if a == b:
        return 0
    return max(1, abs(ordered(a) - ordered(b)))


def verdicts():
    st = {e["name"]: e["verdict"] for e in json.load(open(os.path.join(build.EXE_DIR, "status.json")))}
    return st


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    build.add_path_args(ap)
    ap.add_argument("--configs", default=",".join(CONFIGS), help="comma-separated (vc5 is always built)")
    ap.add_argument("--count", type=int, default=20000, help="records per function")
    ap.add_argument("--seed", type=int, default=1)
    a = ap.parse_args()
    names = ["vc5"] + [n for n in a.configs.split(",") if n and n != "vc5"]
    for n in names:
        if n not in CONFIGS:
            sys.exit("unknown configuration %r (have: %s)" % (n, ", ".join(CONFIGS)))
    build.resolve_paths(a, need=("vc5",))
    os.makedirs(OUT, exist_ok=True)

    st = verdicts()
    print("retail oracle (MSVC 5.0 build) per function, status.json:")
    for fn in sorted({f for form in FORMS for f in form[3]}):
        print("  %-48s %s" % (fn, st.get(fn, "?")))

    inputs = os.path.join(OUT, "inputs.bin")
    write_inputs(inputs, a.count, a.seed)
    results = {}
    for n in names:
        exe = build_config(a, n, os.path.join(OUT, n))
        res = os.path.join(OUT, n, "results.bin")
        cw = run_config(n, exe, inputs, res)
        results[n] = read_results(res)
        print("%-14s built and run (%s)" % (n, cw))

    ref = results["vc5"]
    worst_total = {}
    for i, (form, _, _, _) in enumerate(FORMS):
        print("\n%s (%d records)" % (form, len(ref[i])))
        print("  %-14s %8s %8s %8s %8s  %s" % ("config", "exact", "1 ulp", "2 ulp", ">2 ulp", "worst"))
        for n in names[1:]:
            hist = [0, 0, 0, 0]
            worst, worst_rec = 0, -1
            for k, (r, o) in enumerate(zip(ref[i], results[n][i])):
                m = max(ulp(x, y) for x, y in zip(r, o))
                hist[min(m, 3)] += 1
                if m > worst:
                    worst, worst_rec = m, k
            exact = 100.0 * hist[0] / max(1, len(ref[i]))
            worst_total.setdefault(n, []).append(exact)
            print("  %-14s %7.2f%% %8d %8d %8d  %s" % (n, exact, hist[1], hist[2], hist[3],
                                                    "%d ulp (record %d)" % (worst, worst_rec) if worst else "-"))
    print("\nexact records, mean over the functions:")
    for n in names[1:]:
        print("  %-14s %7.2f%%" % (n, sum(worst_total[n]) / len(worst_total[n])))


if __name__ == "__main__":
    main()
