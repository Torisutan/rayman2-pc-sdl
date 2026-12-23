#!/usr/bin/env python3
"""Build GliVd1vf.dll (the 3dfx Voodoo renderer: the game's GLI driver over Glide 2.x) with the retail
toolchain, and check it. Same build as tools/build_wavmw.py, for this DLL.

Toolchain: MSVC 5.0 SP3 cl (GliVd1vf.dll/tu.json base_flags: /O2 /Gy /MD), LINK 5.10 /DLL at 0x10000000
against VC5's msvcrt and user32 libraries, the DirectX 5 SDK's ddraw.lib and an import library of
glide2x.dll. A TU with `flags` in tu.json is compiled with those (the clip file without /Gy, so LINK does
not fold its identical functions). Without --dx5, VC5's own ddraw.lib is used: the DLL works the same, only
the import hint of DirectDrawCreate is 6 and not the original's 5. The headers are searched in GliVd1vf.dll/include, then
GliDX6vf.dll/include and Rayman2.exe/include (the driver shares its engine-facing code with the Direct3D
driver; a few sources are GliDX6vf.dll/src files), then the Glide 2.x SDK.

Glide 2.x SDK: the 3dfx Glide source release (sst1/glide/src/glide.h, sst1/init, swlibs/fxmisc), given
with --glide2x as its root directory. The import library is made from GliVd1vf.dll/glide2x.def with
Visual C++ 6.0's lib.exe (VC5's LIB strips the leading '_' of the import names; glide2x.dll exports
"_grDrawTriangle@12" as is): its members are then marked to import that very name.

The link time stamp comes from the link environment, not from the sources: with --glv it is copied
from your original DLL after linking (only that field), so the build can be compared whole.

Paths (given once, then remembered in local.json):
  --vc5 DIR      MSVC 5.0 SP3 (bin/, include/, lib/, redist/)
  --vc6 DIR      Visual C++ 6.0 (VC98/Bin/lib.exe)
  --glide2x DIR  the Glide 2.x SDK source root
  --dx5 DIR      optional: the DirectX 5 SDK (lib/ddraw.lib)
  --glv DLL      your game's GliVd1vf.dll (GOG install: DLL/GliVd1vf.dll), for --check and the time stamp

Output: build/GliVd1vf/GliVd1vf.dll and .map.
--check: every function of GliVd1vf.dll/status.json at its link address against the original DLL,
relocation sites (from the TU's .obj) masked, plus a whole-file comparison. Exit 1 if an EXACT row regressed.

Usage: python tools/build_glivd1.py [--vc5 DIR] [--vc6 DIR] [--glide2x DIR] [--dx5 DIR] [--glv DLL] [--check]
           [--out DIR]
"""
import argparse
import concurrent.futures as cf
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import build  # noqa: E402  (local.json paths)
import build_wavmw as b  # noqa: E402

b.configure("GliVd1vf", "glv")


def glide_env(a, cfg):
    """VC5 environment; "{glide2x}" in a tu.json include directory is the --glide2x root, "{dx5}" in a
    library directory (searched before VC5's) the --dx5 root."""
    e = dict(os.environ)
    e["PATH"] = os.pathsep.join([os.path.join(a.vc5, "bin"), os.path.join(a.vc5, "redist"), e.get("PATH", "")])
    inc = [d.replace("{glide2x}", a.glide2x) if d.startswith("{glide2x}") else os.path.join(build.ROOT, d)
           for d in cfg["include"]]
    e["INCLUDE"] = ";".join(inc + [os.path.join(a.vc5, "include")])
    sdk = [d.replace("{dx5}", a.dx5) for d in cfg.get("lib_dirs", [])] if a.dx5 else []
    e["LIB"] = os.pathsep.join(sdk + [os.path.join(a.vc5, "lib")])
    return e


b.vc5_env = glide_env


def name_import_lib(a, def_path, lib):
    """Import library from a .def whose names are glide2x.dll's exported names verbatim: VC6 LIB writes
    short import members (LINK 5.10 reads them); their name type is set to IMPORT_OBJECT_NAME (1), so the
    import name is the public symbol itself, as the original GliVd1vf.dll imports it. A line's "; hint N"
    comment goes into the member's hint word (LIB numbers the .def's own names)."""
    hints = dict(re.findall(r"^\s+(\S+)\s*; hint (\d+)", open(def_path).read(), re.M))
    p = subprocess.run([os.path.join(a.vc6, "VC98", "Bin", "lib.exe"), "/nologo", "/machine:ix86",
                        "/def:" + def_path, "/out:" + lib], cwd=os.path.dirname(lib), capture_output=True,
                       text=True, errors="replace")
    if p.returncode:
        sys.exit("lib %s: %s" % (def_path, (p.stdout + p.stderr).strip()))
    d = bytearray(open(lib, "rb").read())
    o = 8
    while o + 60 <= len(d):
        size = int(d[o + 48:o + 58].decode().strip())
        m = o + 60
        if d[m:m + 4] == b"\x00\x00\xff\xff":           # IMPORT_OBJECT_HEADER: Type word at +18
            t = d[m + 18] | d[m + 19] << 8
            t = (t & ~(7 << 2)) | (1 << 2)              # NameType bits 2..4 = IMPORT_OBJECT_NAME (1)
            d[m + 18], d[m + 19] = t & 0xFF, t >> 8
            h = hints.get(bytes(d[m + 20:d.index(0, m + 20)]).decode()[1:])     # symbol without LIB's '_'
            if h is not None:
                d[m + 16], d[m + 17] = int(h) & 0xFF, int(h) >> 8
        o = m + size + (size & 1)
    open(lib, "wb").write(d)


def libs(a, cfg, out):
    """tu.json libs; "@name" is the import library of <DLL>/<name>.def."""
    r = []
    for l in cfg["libs"]:
        if l.startswith("@"):
            lib = os.path.join(out, l[1:] + ".lib")
            name_import_lib(a, os.path.join(b.DLL_DIR, l[1:] + ".def"), lib)
            r.append(lib)
        else:
            r.append(l)
    return r


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--vc5")
    ap.add_argument("--vc6")
    ap.add_argument("--glide2x")
    ap.add_argument("--dx5", help="DirectX 5 SDK (lib/ddraw.lib), optional")
    ap.add_argument("--glv", help="your game's GliVd1vf.dll (for --check and the time stamp)")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--out", default=b.OUT)
    ap.add_argument("--jobs", type=int, default=6)
    a = build.resolve_paths(ap.parse_args(),
                            need=("vc5", "vc6", "glide2x") + (("glv",) if "--check" in sys.argv else ()))
    out = os.path.abspath(a.out)
    os.makedirs(out, exist_ok=True)
    cfg = b.load_cfg()
    entries = cfg["link_order"]
    srcs = [t["src"] for t in entries]
    with cf.ThreadPoolExecutor(a.jobs) as ex:
        fails = [r for r in ex.map(lambda t: b.build_one(a, cfg, t, out), entries) if r[1]]
    print("compile: %d/%d OK" % (len(srcs) - len(fails), len(srcs)))
    for src, err in fails:
        print("  FAIL %s: %s" % (src, err))
    if fails:
        return 1
    dll = os.path.join(out, cfg["out_name"])
    rsp = os.path.join(out, "link.rsp")
    with open(rsp, "w") as f:
        f.write("\n".join('"%s"' % b.obj_path(out, s) for s in srcs) + "\n")
    cmd = [os.path.join(a.vc5, "bin", "link.exe"), "/NOLOGO", "/DLL", "/MACHINE:IX86", "/SUBSYSTEM:WINDOWS",
           "/BASE:0x10000000", "/MAP:" + os.path.join(out, b.NAME + ".map"), "/OUT:" + dll] + cfg["ldflags"] + \
        ["@" + rsp] + libs(a, cfg, out)
    p = subprocess.run(cmd, cwd=out, env=glide_env(a, cfg), capture_output=True, text=True, errors="replace")
    if p.returncode or not os.path.exists(dll):
        print("LINK FAILED")
        print((p.stdout + p.stderr).strip()[-3000:])
        return 1
    if a.glv:
        b.stamp(dll, a.glv)
    print("LINK OK -> %s (%d bytes)%s" % (dll, os.path.getsize(dll), "; time stamp from " + a.glv if a.glv else ""))
    if a.check:
        return 0 if b.check(a, out, cfg) else 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
