#!/usr/bin/env python3
"""Make a skin file for Rayman (docs/PLAN.md "Skins") from a folder with textures.

  python3 tools/skin_pack.py FOLDER OUT.r2skin

The folder has a PNG for each texture, named as the original's it stands for (without that one's folder and
ending, in any case): 8 bits a channel, RGB or RGBA, sides of 8 to 1024 that are powers of 2. And skin.json:
  name      the skin's name
  entries   the lines of the menu's list: a name, and the shape of the parts, "original" or "smooth"
  glows     textures whose yellow and red give light in the modern renderer (may be left out)
Names are 1 to 15 of A-Z, 0-9 and space.

The file, little-endian: "R2SK", version 1, the number of sections, the CRC-32 of all that follows; then the
sections: 4 letters, the size in bytes, the data, filled up to a multiple of 4. A reader skips those it
does not know.
  NAME  the name
  TEXT  count; each: width, height, RGBA texels, the first row where v is 0 (the picture's last)
  SWAP  count; each: the original's name in 28 bytes, the number in TEXT, flags (1: glows)
  LOOK  count; each entry: its name in 16 bytes, its shape (0: the original parts, 1: the rounder ones)
"""
import json
import os
import re
import struct
import sys
import zlib

MAX_TEXTURES = 32
SHAPES = {"original": 0, "smooth": 1}
NAME = re.compile(r"[A-Z0-9 ]{1,15}")


def unfilter(kind, row, above, step):
    for i in range(len(row)):
        left = row[i - step] if i >= step else 0
        up = above[i]
        corner = above[i - step] if i >= step else 0
        if kind == 1:
            guess = left
        elif kind == 2:
            guess = up
        elif kind == 3:
            guess = (left + up) // 2
        else:
            to = [abs(up - corner), abs(left - corner), abs(left + up - 2 * corner)]
            guess = (left, up, corner)[to.index(min(to))]
        row[i] = (row[i] + guess) & 0xFF


def read_png(path):
    """Width, height and the rows of RGBA, from the top."""
    with open(path, "rb") as f:
        data = f.read()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        sys.exit("%s: not a PNG" % path)
    at, packed, head = 8, b"", None
    while at < len(data):
        size, kind = struct.unpack_from(">I4s", data, at)
        if kind == b"IHDR":
            head = struct.unpack_from(">IIBBBBB", data, at + 8)
        elif kind == b"IDAT":
            packed += data[at + 8:at + 8 + size]
        at += size + 12
    width, height, depth, color, _, _, interlaced = head
    if depth != 8 or color not in (2, 6) or interlaced:
        sys.exit("%s: must be RGB or RGBA with 8 bits a channel, not interlaced" % path)
    if any(side not in (8, 16, 32, 64, 128, 256, 512, 1024) for side in (width, height)):
        sys.exit("%s: %d x %d, the sides must be powers of 2 from 8 to 1024" % (path, width, height))
    step = 3 if color == 2 else 4
    raw, above, rows = zlib.decompress(packed), bytearray(width * step), []
    for y in range(height):
        start = y * (width * step + 1)
        row = bytearray(raw[start + 1:start + 1 + width * step])
        if raw[start]:
            unfilter(raw[start], row, above, step)
        above = row
        if step == 3:
            full = bytearray(b"\xff" * (width * 4))
            for channel in range(3):
                full[channel::4] = row[channel::3]
            row = full
        rows.append(bytes(row))
    return width, height, rows


def name_bytes(name, size):
    if not NAME.fullmatch(name):
        sys.exit("skin.json: the name %r is not 1 to 15 of A-Z, 0-9 and space" % name)
    return name.encode().ljust(size, b"\0")


def pack(folder):
    with open(os.path.join(folder, "skin.json"), encoding="utf-8") as f:
        skin = json.load(f)
    names = sorted(name[:-4] for name in os.listdir(folder) if name.lower().endswith(".png"))
    glows = skin.get("glows", [])
    if not 1 <= len(names) <= MAX_TEXTURES:
        sys.exit("%s: %d textures, must be 1 to %d" % (folder, len(names), MAX_TEXTURES))
    if set(glows) - set(names):
        sys.exit("skin.json: no texture %s" % ", ".join(sorted(set(glows) - set(names))))
    text = swap = struct.pack("<I", len(names))
    for number, name in enumerate(names):
        if len(name.encode()) > 27:
            sys.exit("%s: the name is longer than 27" % name)
        width, height, rows = read_png(os.path.join(folder, name + ".png"))
        text += struct.pack("<II", width, height) + b"".join(reversed(rows))
        swap += struct.pack("<28sII", name.encode(), number, int(name in glows))
    looks = struct.pack("<I", len(skin["entries"]))
    for entry in skin["entries"]:
        looks += name_bytes(entry["name"], 16) + struct.pack("<I", SHAPES[entry["shape"]])
    sections = ((b"NAME", name_bytes(skin["name"], 16)), (b"TEXT", text), (b"SWAP", swap), (b"LOOK", looks))
    body = b"".join(kind + struct.pack("<I", len(data)) + data + bytes(-len(data) % 4) for kind, data in sections)
    return b"R2SK" + struct.pack("<III", 1, len(sections), zlib.crc32(body)) + body


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    data = pack(sys.argv[1])
    os.makedirs(os.path.dirname(os.path.abspath(sys.argv[2])), exist_ok=True)
    with open(sys.argv[2], "wb") as f:
        f.write(data)


if __name__ == "__main__":
    main()
