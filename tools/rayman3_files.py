"""The files of Rayman 3 for the PC: its levels, its textures, and the folder they are in."""
import os
import struct
import sys

from body_moves import Tables
from skin_file import given_folders, in_folder, run

TRIANGLE_ELEMENT, BONE_ELEMENT = 1, 13
HALF_SEEN = 128

DATA = "Gamedatabin"
ARCHIVES = ("tex32_1.cnt", "tex32_2.cnt")


class Level:
    """A file of a level, its own or the one all have, FIX.LVL: its bytes and the places in it that are pointers into it."""
    FIXED, OWN = range(2)

    def __init__(self, data, name=None):
        """name: of the level; None: what all have"""
        folder, name, number = (data, "fix", self.FIXED) if name is None else (in_folder(data, name), name, self.OWN)
        with open(in_folder(folder, name + ".lvl"), "rb") as file:
            self.data = file.read()
        with open(in_folder(folder, name + ".ptr"), "rb") as file:
            table = file.read()
        count, = struct.unpack_from("<I", table, 0)
        self.pointers = {}
        for i in range(count):
            of_file, place = struct.unpack_from("<II", table, 4 + 8 * i)
            # the others go to another file
            if of_file == number and place + 8 <= len(self.data):
                self.pointers[place + 4] = struct.unpack_from("<I", self.data, place + 4)[0] + 4

    def half(self, place):
        return self.halves(place, 1)[0]

    def halves(self, place, count):
        return struct.unpack_from("<%dH" % count, self.data, place)

    def floats(self, place, count):
        return struct.unpack_from("<%df" % count, self.data, place)


class Moves(Tables):
    """The moves of who is in a file: a list of pointers to the nine tables, the keys, and the links from bones to channels."""
    KEYS, LINKS, POINTERS = 9, 12, 13

    def __init__(self, level):
        def is_list(place):
            to = [level.pointers.get(place + 4 * i, -1) for i in range(-1, self.POINTERS + 1)]
            return (-1 not in to[1:-1] and to[0] == to[-1] == -1 and all(a < b for a, b in zip(to[1:10], to[2:11])) and to[-2] > to[-3]
                    and (to[3] - to[2]) % self.SIZES[self.VECTOR] == 0)

        lists = [place for place in sorted(level.pointers) if is_list(place)]
        if len(lists) != 1:
            raise ValueError("%d lists of moves" % len(lists))
        places = [level.pointers[lists[0] + 4 * i] for i in range(self.POINTERS)]
        super().__init__(level.data, places[:self.KEYS], level.data, places[self.KEYS], places[self.LINKS])


class Textures:
    """An archive of textures, *.cnt."""

    def __init__(self, path):
        self.path, self.files = path, {}
        with open(path, "rb") as file:
            folders, count, coded, _, key = struct.unpack("<IIBBB", file.read(11))

            def text():
                size, = struct.unpack("<I", file.read(4))
                return bytes(c ^ key if coded else c for c in file.read(size)).decode("latin-1").lower()

            names = [text() for _ in range(folders)]
            file.read(1)
            for _ in range(count):
                folder, = struct.unpack("<i", file.read(4))
                name = text()
                file_key, _, place, size = struct.unpack("<4s3I", file.read(16))
                self.files[(names[folder] + "\\" if folder >= 0 else "") + name] = file_key, place, size

    def read(self, name):
        """width, height, colours"""
        key, place, size = self.files[name]
        with open(self.path, "rb") as file:
            file.seek(place)
            data = bytearray(file.read(size))
        for i in range(size - size % 4):
            data[i] ^= key[i % 4]
        return decoded(data)


def decoded(data):
    """a .gf: blue, green and red (and what is seen) one after the other, each with its smaller copies, in runs"""
    _, width, height, channels, copies, repeat = struct.unpack_from("<3I3B", data)
    if channels not in (3, 4) or not 0 < width <= 1024 or not 0 < height <= 1024:
        raise ValueError("a texture of another kind")
    whole = sum(max(1, width >> i) * max(1, height >> i) for i in range(max(1, copies)))
    planes, place = [], 15
    for _ in range(channels):
        plane = bytearray()
        while len(plane) < whole:
            if data[place] == repeat:
                plane += bytes([data[place + 1]]) * data[place + 2]
                place += 3
            else:
                plane.append(data[place])
                place += 1
        planes.append(plane[:width * height])
    texels = list(zip(*reversed(planes[:3])))
    if channels == 4:
        texels = [texel if seen >= HALF_SEEN else None for texel, seen in zip(texels, planes[3])]
    return width, height, texels


def find_models(level, sizes, boneless=()):
    """points and triangles: its place, for the sizes that are there. boneless: those of the sizes that have no bones"""
    found = {}
    for place in sorted(level.pointers):
        if any(place + k not in level.pointers for k in (-16, -12, 4)) or place + 24 > len(level.data):
            continue
        points, count = level.halves(place + 20, 2)
        if all(points != size[0] for size in sizes) or not 0 < count < 32:
            continue
        kinds, elements = level.halves(level.pointers[place], count), level.pointers[place + 4]
        if any(elements + 4 * i not in level.pointers for i in range(count)):
            continue
        triangles = sum(level.half(level.pointers[elements + 4 * i] + 4) for i, kind in enumerate(kinds) if kind == TRIANGLE_ELEMENT)
        if (points, triangles) in sizes and (BONE_ELEMENT in kinds) != ((points, triangles) in boneless):
            found[points, triangles] = place
    return found


def archives_of(data):
    return [Textures(in_folder(data, name)) for name in ARCHIVES]


def read_texture(archives, name):
    path = "charact\\%s.gf" % name
    for archive in archives:
        if path in archive.files:
            return archive.read(path)
    raise KeyError(path)


def data_folder(game):
    """the game's Gamedatabin, which may also be given itself; None: this is not the game"""
    for folder in (in_folder(game, DATA), game):
        if os.path.isfile(in_folder(folder, "fix.lvl")):
            return folder
    return None


def convert_game(usage, needed, convert):
    """what a converter's command does; needed: the files it reads besides those of every level; convert(data, folder)"""
    game, folder = given_folders(usage)
    data = data_folder(game)
    if data is None:
        sys.exit("%s is not Rayman 3's folder: there is no %s with a fix.lvl in it" % (game, DATA))
    missing = [name for name in ("fix.ptr", *ARCHIVES, *needed) if not os.path.isfile(in_folder(data, name))]
    if missing:
        sys.exit("%s does not have the whole game: %s is not there" % (data, missing[0]))
    run(lambda: convert(data, folder), "the game's files are not as expected: is this Rayman 3 for the PC?")
