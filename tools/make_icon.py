"""Write the modern build's icon (Rayman2.exe/src/app/Rayman2.rc includes it).

The design is simple geometry, drawn here so no opaque binary sits in the tree: a rounded square
in the hero's purple with a white ring on the chest and a red scarf (collar, knot and two tails).
One PNG image per size (16, 32, 48, 256 px), packed into an .ico. Standard library only.

    python tools/make_icon.py OUT.ico
    python tools/make_icon.py OUT.png     (one 256 px image: the Linux packages' icon)
"""
import math
import struct
import sys
import zlib

SIZES = (16, 32, 48, 256)
SUPERSAMPLE = 3
PURPLE_HI, PURPLE, PURPLE_LO = (0xA2, 0x3C, 0xB8), (0x7A, 0x24, 0x93), (0x46, 0x12, 0x5E)
WHITE, WHITE_LO = (0xFA, 0xF8, 0xFF), (0xC9, 0xC2, 0xDA)
RED_HI, RED, RED_LO = (0xF0, 0x4A, 0x3A), (0xD0, 0x22, 0x1E), (0x84, 0x10, 0x14)
SHADOW = (0x20, 0x05, 0x30)
SCARF_LIFT = 0.05                       # scarf sits this far above its first draft


def cover(d):
    """Coverage of a sample whose centre lies d samples inside an edge (box filter, 1 sample wide)."""
    return min(1.0, max(0.0, d + 0.5))


def mix(a, b, t):
    t = min(1.0, max(0.0, t))
    return [a[i] + (b[i] - a[i]) * t for i in range(3)]


def over(dst, src, a):
    """Paint colour src with coverage a over dst = (rgb, alpha), straight alpha."""
    rgb, da = dst
    oa = a + da * (1 - a)
    if oa <= 0:
        return [0, 0, 0], 0.0
    return [(src[i] * a + rgb[i] * da * (1 - a)) / oa for i in range(3)], oa


# signed distances: negative inside, units of the image side ---------------------------------------
def sd_tile(u, v, h=0.47, r=0.20):
    qx, qy = abs(u) - (h - r), abs(v) - (h - r)
    return math.hypot(max(qx, 0.0), max(qy, 0.0)) + min(max(qx, qy), 0.0) - r


def sd_poly(u, v, pts):
    d, s, j = (u - pts[0][0]) ** 2 + (v - pts[0][1]) ** 2, 1.0, len(pts) - 1
    for i in range(len(pts)):
        ex, ey = pts[j][0] - pts[i][0], pts[j][1] - pts[i][1]
        wx, wy = u - pts[i][0], v - pts[i][1]
        t = min(1.0, max(0.0, (wx * ex + wy * ey) / (ex * ex + ey * ey)))
        d = min(d, (wx - ex * t) ** 2 + (wy - ey * t) ** 2)
        c1, c2, c3 = v >= pts[i][1], v < pts[j][1], ex * wy > ey * wx
        if c1 == c2 == c3:
            s = -s
        j = i
    return s * math.sqrt(d)


def sd_scarf(u, v):
    """Collar (an arc band across the top), knot at the upper right, two tails blowing outwards."""
    v += SCARF_LIFT
    d = math.hypot(u, v + 0.95)
    collar = max(0.58 - d, d - 0.70)
    cx, cy = 0.22, -0.22
    knot = math.hypot(u - cx, v - cy) - 0.055
    t1 = sd_poly(u, v, [(cx + 0.02, cy - 0.03), (0.52, cy - 0.17), (0.50, cy - 0.07), (cx + 0.04, cy + 0.03)]) - 0.01
    t2 = sd_poly(u, v, [(cx + 0.02, cy), (0.53, cy + 0.04), (0.49, cy + 0.13), (cx, cy + 0.05)]) - 0.01
    return min(collar, knot, t1, t2)


# layers ------------------------------------------------------------------------------------------
def shadow(px, d, soft=0.035, strength=0.35):
    return over(px, SHADOW, max(0.0, 1 - max(d, 0.0) / soft) * strength)


def sample(u, v, n):
    """RGBA at (u, v), centre 0 and edges +-0.5, for an image n samples wide."""
    # purple body, lit from the upper left, darker towards the rim
    t = math.hypot(u + 0.25, v + 0.35)
    rgb = mix(PURPLE_HI, PURPLE, t * 1.6) if t < 0.6 else mix(PURPLE, PURPLE_LO, (t - 0.6) / 0.5)
    tile = sd_tile(u, v)
    px = (mix(PURPLE_LO, rgb, min(1.0, -tile / 0.06) * 0.5 + 0.5), cover(-tile * n))
    # white ring: radii 0.19 .. 0.30, with a drop shadow
    ds = math.hypot(u - 0.012, v - 0.018)
    px = shadow(px, max(0.19 - ds, ds - 0.30))
    d = math.hypot(u, v)
    ring = min(cover((d - 0.19) * n), cover((0.30 - d) * n))
    px = over(px, mix(WHITE, WHITE_LO, ((u * 0.7 + v * 0.9) / 0.30 * 0.5 + 0.5) * 0.9 - 0.15), ring)
    # red scarf, with a drop shadow, darker edges and cloth folds
    px = shadow(px, sd_scarf(u - 0.01, v - 0.02))
    d = sd_scarf(u, v)
    rgb = mix(RED_LO, RED, 0.35 + 0.65 * min(1.0, -d / 0.05))
    rgb = mix(rgb, RED_HI, (0.5 + 0.5 * math.sin((v - u * 0.3) * 80)) * 0.45)
    px = over(px, rgb, cover(-d * n))
    return px[0], min(px[1], cover(-tile * n))


def pixel(x, y, n):
    """RGBA at pixel (x, y) of an n x n image, SUPERSAMPLE^2 samples per pixel."""
    ss, acc = SUPERSAMPLE, [0.0] * 4
    for j in range(ss):
        for i in range(ss):
            rgb, a = sample((x + (i + 0.5) / ss) / n - 0.5, (y + (j + 0.5) / ss) / n - 0.5, n * ss)
            for k in range(3):
                acc[k] += rgb[k] * a
            acc[3] += a
    rgb = [acc[k] / acc[3] if acc[3] else 0.0 for k in range(3)]
    return bytes([int(c + 0.5) for c in rgb] + [int(acc[3] / (ss * ss) * 255 + 0.5)])


def png(n):
    raw = b"".join(b"\0" + b"".join(pixel(x, y, n) for x in range(n)) for y in range(n))

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", n, n, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def ico():
    images = [png(n) for n in SIZES]
    out = struct.pack("<HHH", 0, 1, len(images))
    offset = 6 + 16 * len(images)
    for n, img in zip(SIZES, images):
        out += struct.pack("<BBBBHHII", n % 256, n % 256, 0, 0, 1, 32, len(img), offset)
        offset += len(img)
    return out + b"".join(images)


if __name__ == "__main__":
    with open(sys.argv[1], "wb") as f:
        f.write(png(SIZES[-1]) if sys.argv[1].lower().endswith(".png") else ico())
