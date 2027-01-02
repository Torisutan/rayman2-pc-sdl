#!/usr/bin/env python3
"""Check tools/rayman3_files.py on a small game made here, without Rayman 3. The other checks of Rayman 3 use that game, too.

  python3 tools/rayman3_files_check.py

Exit code 0 when every check holds.
"""
import io
import os
import struct
import sys
import tempfile
import unittest
import unittest.mock

import rayman3_files

RED, GREEN = (250, 10, 20), (30, 240, 50)
BODY_BONES = (0, 6, 11, 8, 7, 14)
HAND_BONES = (2, 1)


class Writer:
    """a level's bytes, and the places of its pointers"""

    def __init__(self):
        self.data, self.pointers = bytearray(4), []

    def put(self, form, *values):
        place = len(self.data)
        self.data += struct.pack("<" + form, *values)
        self.data += bytes(-len(self.data) % 4)
        return place

    def point(self, place, to):
        struct.pack_into("<I", self.data, place, to - 4)
        self.pointers.append(place - 4)


def add_model(writer, bones):
    """for each bone a triangle of its own; then a shadow of one triangle"""
    count = 3 * len(bones)
    points = writer.put("%df" % (3 * count), *(v for i in range(count) for v in (float(i), float(i % 3), 1.0)))
    normals = writer.put("%df" % (3 * count), *(0.0, 0.0, 1.0) * count)

    def mesh(faces):
        element = writer.put("10I", 0, len(faces) | 3 << 16, *(0,) * 8)
        corners = writer.put("%dH" % (3 * len(faces)), *(i for face in faces for i in face))
        corner_uvs = writer.put("%dH" % (3 * len(faces)), *(0, 1, 2) * len(faces))
        uvs = writer.put("6f", 0.0, 0.0, 1.0, 0.0, 0.0, 1.0)
        for at, to in ((12, corners), (16, corner_uvs), (24, uvs)):
            writer.point(element + at, to)
        return element

    body, shadow = mesh([(3 * i, 3 * i + 1, 3 * i + 2) for i in range(len(bones))]), mesh([(0, 1, 2)])
    weighed = [(i, bone) for i, bone in enumerate(b for b in bones for _ in range(3)) if bone]
    skin = writer.put("3I", 0, 0, len(weighed))
    entries = writer.put("%dI" % (2 * len(weighed)), *(0,) * (2 * len(weighed)))
    writer.point(skin, entries)
    for k, (point, bone) in enumerate(weighed):
        # a weaker bone beside it
        writer.point(entries + 8 * k, writer.put("HBxHBx", 20000, 12, 45535, bone))
        struct.pack_into("<HB", writer.data, entries + 8 * k + 4, point, 2)
    kinds, elements = writer.put("3H", 1, 1, 13), writer.put("3I", 0, 0, 0)
    for i, element in enumerate((body, shadow, skin)):
        writer.point(elements + 4 * i, element)
    place = writer.put("10I", *(0,) * 10) + 16
    for at, to in ((-16, points), (-12, normals), (0, kinds), (4, elements)):
        writer.point(place + at, to)
    struct.pack_into("<2H", writer.data, place + 20, count, 3)
    return count, len(bones) + 1


def picture(color, size=8):
    """blue, green and red, each with a copy of half the size, in runs and one value by itself"""
    planes = b""
    for value in reversed(color):
        planes += bytes((value, 7, value, size * size - 1)) + bytes((7, value, size * size // 4))
    return struct.pack("<3I3B", 888, size, size, 3, 2, 7) + planes


def archive(names):
    key, code = 1, b"\x05\x06\x07\x08"
    text = lambda name: struct.pack("<I", len(name)) + bytes(c ^ key for c in name.encode())
    head = struct.pack("<IIBBB", 1, len(names), 1, 1, key) + text("charact") + b"\0"
    size = len(head) + sum(4 + len(text(name + ".gf")) + 16 for name in names)
    rows, body = b"", b""
    for name, data in names.items():
        rows += struct.pack("<i", 0) + text(name + ".gf") + struct.pack("<4s3I", code, 0, size + len(body), len(data))
        whole = len(data) - len(data) % 4
        body += bytes(c ^ code[i % 4] if i < whole else c for i, c in enumerate(data))
    return head + rows + body


def make_game(folder, name="Gamedatabin"):
    """its folder and the sizes of the body and of the hands"""
    data, writer = os.path.join(folder, name), Writer()
    os.makedirs(data)
    sizes = add_model(writer, BODY_BONES), add_model(writer, HAND_BONES)
    table = [(0, place) for place in writer.pointers] + [(1, 0)]
    files = {"FIX.lvl": bytes(writer.data), "fix.PTR": struct.pack("<I", len(table)) + b"".join(struct.pack("<II", *row) for row in table),
             "tex32_1.cnt": archive({"rayhands_x": picture(GREEN)}), "Tex32_2.cnt": archive({"RAYMAN": picture(RED)}),
             "WOOD_10/Wood_10.LVL": bytes(8), "WOOD_10/wood_10.ptr": bytes(4), "Wood_50/WOOD_50.lvl": bytes(8), "Wood_50/wood_50.PTR": bytes(4),
             "World/SOUND/Wood_10.HXC": b"", "World/SOUND/DATA.hos": b"", "World/SOUND/data.HST": b""}
    os.makedirs(os.path.join(data, "World", "SOUND"))
    for level in ("WOOD_10", "Wood_50"):
        os.makedirs(os.path.join(data, level))
    for file_name, content in files.items():
        with open(os.path.join(data, file_name), "wb") as file:
            file.write(content)
    return sizes


def sections(path):
    with open(path, "rb") as file:
        data = file.read()
    found, place = {}, 16
    while place < len(data):
        size, = struct.unpack_from("<I", data, place + 4)
        found[data[place:place + 4].decode()] = data[place + 8:place + 8 + size]
        place += 8 + size + -size % 4
    return found


def pieces(data):
    """points and the texture's number of each"""
    found, place = [], 4
    for _ in range(*struct.unpack_from("<I", data)):
        points, uvs, faces, texture = struct.unpack_from("<4I", data, place)
        found.append(([struct.unpack_from("<3f", data, place + 16 + 12 * i) for i in range(points)], texture))
        place += 16 + 24 * points + 8 * uvs + 12 * faces
    return found


def told(converter, *folders):
    with unittest.mock.patch.object(sys, "argv", ["converter", *folders]), \
         unittest.mock.patch.object(sys, "stdout", io.TextIOWrapper(io.BytesIO(), "cp1252")), unittest.TestCase().assertRaises(SystemExit) as end:
        converter.main()
    return end.exception.code


class Files(unittest.TestCase):
    def test_runs_end_where_the_texture_does(self):
        self.assertEqual(rayman3_files.decoded(picture(RED)), (8, 8, [RED] * 64))
        with self.assertRaises(IndexError):
            rayman3_files.decoded(picture(RED)[:-3])
        with self.assertRaises(ValueError):
            rayman3_files.decoded(struct.pack("<3I3B", 888, 8, 8, 1, 1, 0) + bytes(64))

    def test_the_folder_may_be_the_data_itself_whatever_its_capitals(self):
        with tempfile.TemporaryDirectory() as folder:
            make_game(folder, "GAMEDATABIN")
            data = os.path.join(folder, "GAMEDATABIN")
            for given in (folder, data):
                self.assertTrue(os.path.samefile(rayman3_files.data_folder(given), data))
            self.assertIsNone(rayman3_files.data_folder(os.path.join(folder, "none")))

    def test_a_level_of_its_own(self):
        with tempfile.TemporaryDirectory() as folder:
            os.makedirs(os.path.join(folder, "Wood_10"))
            for end, data in (("LVL", struct.pack("<4I", 0, 8, 12, 0)), ("ptr", struct.pack("<5I", 2, 1, 0, 0, 4))):
                with open(os.path.join(folder, "Wood_10", "WOOD_10." + end), "wb") as file:
                    file.write(data)
            # the second pointer goes to what all levels have
            self.assertEqual(rayman3_files.Level(folder, "wood_10").pointers, {4: 12})


if __name__ == "__main__":
    unittest.main()
