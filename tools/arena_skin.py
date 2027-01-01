#!/usr/bin/env python3
"""Make skins for Rayman from your own copy of Rayman Arena (GameCube, the American disc).

  python3 tools/arena_skin.py DISC [USER_DIR]

DISC      the folder with the disc's extracted files (the one with MENUbin in it); only read
USER_DIR  the folder the port's ubi.ini is in; default: $RAYMAN2_USER_DIR, else where the port keeps it on this
          system. With a portable.txt that is the game folder: give it here

Writes a file for each of SKINS and CHARACTERS below in USER_DIR/Skins, which Port Options then lists: the
first two in Rayman's own moves, the others with their own body and moves. The models, moves and textures
are Ubisoft's: the files are for the owner of the disc and not to be passed on.

The file is described in tools/skin_file.py.
"""
import os
import struct
import sys

if sys.version_info < (3, 8):
    sys.exit("this needs Python 3.8 or newer, this is %d.%d" % sys.version_info[:2])

import arena_body
import arena_sound
import body_moves
import body_sounds
from skin_file import check_own_skins, cut_pieces, given_folders, in_folder, pack_file, run, save, skin_path, texture_section, write_pieces

PODIUM = "MENUbin/podium/podium"
BONE_ELEMENT, TRIANGLE_ELEMENT = 13, 1
CMPR = 14
# points and triangles of the two models of him; other characters have 17 bones, too
RAYMAN, RAYMAN_SHOUTING = (678, 1236), (679, 1238)

# Which part of the character a bone moves; hands and feet: one of the two, the game mirrors it
BONE_PART = {0: "torso", 12: "torso", 3: "scarf", 10: "foot", 13: "foot", 16: "hand", 1: "hand", 15: "head",
             4: "hair_left", 6: "hair_left", 8: "hair_left", 5: "hair_right", 7: "hair_right", 9: "hair_right"}

# Each skin: file, name in the menu, the texture's place in podium.tpl
SKINS = (("arena", "ARENA", 28), ("arena_dark", "ARENA DARK", 29))

# Where the pupils are in the texture, in texels: a square of which the console leaves out the holes
# (Dark Rayman's is one hole). The port draws all of a solid part, so the square is cut to what is drawn
PUPILS = 104, 1, 128, 23
# Where a character's wings are in its textures. A black band goes around them, which the console shows where the
# wing's triangles reach it: all around the purple one, which has no holes, and as dark teeth on the others
WINGS = {arena_body.TILY: (22, 68, 60, 120)}
NEARLY_BLACK = 60

# Each character with its own body: file, name in the menu, number in arena_body, points and triangles,
# its colours (name, the texture's place in podium.tpl)
CHARACTERS = (
    ("globox", "GLOBOX", arena_body.GLOBOX, (645, 1228),
     (("BLUE", 32), ("STRAWBERRY", 33), ("FLOWERS", 34), ("RAYMAN", 35), ("STRIPES", 36), ("HERO", 37))),
    ("razorbeard", "RAZORBEARD", arena_body.RAZORBEARD, (641, 1106),
     (("RED", 43), ("BLACK", 44), ("BLUE", 45), ("CRIMSON", 46), ("GREEN", 47))),
    ("razorwife", "RAZORWIFE", arena_body.RAZORWIFE, (724, 1085), (("PINK", 48), ("WHITE", 49), ("ORANGE", 50), ("BLUE", 51))),
    ("teensies", "TEENSIES", arena_body.TEENSIES, (670, 1244),
     (("GREEN", 57), ("LEOPARD", 58), ("BLUE", 59), ("RED", 60), ("ORANGE", 61))),
    ("tily", "TILY", arena_body.TILY, (753, 1250), (("ORANGE", 39), ("PURPLE", 40), ("BLUE", 41), ("STRIPES", 42))),
    ("henchman800", "HENCHMAN 800", arena_body.HENCHMAN_800, (457, 752),
     (("RED", 52), ("GREEN", 53), ("STEEL", 54), ("GOLD", 55), ("PINK", 56))),
    ("henchman1000", "HENCHMAN 1000", arena_body.HENCHMAN_1000, (883, 1156),
     (("BROWN", 62), ("GREEN", 63), ("PURPLE", 64), ("RED", 65))),
    ("darkglobox", "DARK GLOBOX", arena_body.DARK_GLOBOX, (333, 564),
     (("DARK PURPLE", 66), ("DARK BLUE", 67), ("DARK RED", 68), ("DARK BLACK", 69))),
)

# Where a piece lies in the original part's place, from a least-squares fit of the two surfaces:
# kind, piece, size of the original part, rows of 4
DEFAULTS = (
    ("torso", "torso", 0.98, ((0.9669, 0.0149, 0.0021, 0.0026), (-0.0149, 0.9669, -0.0035, 0.0645), (-0.0022, 0.0035, 0.9670, 0.0510))),
    ("hand", "hand", 0.79, ((1.0579, -0.0902, 0.1479, 0.8751), (0.0816, 1.0668, 0.0673, 0.1932), (-0.1528, -0.0551, 1.0596, -0.1704))),
    ("foot", "foot", 0.92, ((-0.0117, 0.9879, 0.0121, 0.1032), (-0.9869, -0.0122, 0.0445, -0.2680), (0.0447, -0.0115, 0.9869, 0.9357))),
    ("hair_left", "hair_left", 0.85, ((0.9352, 0.0020, 0.0386, -0.0149), (-0.0025, 0.9359, 0.0139, -0.1551), (-0.0386, -0.0140, 0.9351, -0.9176))),
    ("hair_right", "hair_right", 0.66, ((0.9351, 0.0360, -0.0191, -0.0291), (-0.0358, 0.9353, 0.0070, -0.1474), (0.0194, -0.0063, 0.9358, -0.9156))),
    ("scarf", "scarf", 0.36, ((0.9229, 0.3684, 0.0252, -0.0813), (-0.3685, 0.9232, -0.0021, -0.0800), (-0.0242, -0.0074, 0.9937, -0.2733))),
    ("head", "head", 1.07, ((0.975, 0.0, 0.0, -0.01), (0.0, 0.975, 0.0, -0.06), (0.0, 0.0, 0.975, -0.39))),
)
HEAD = DEFAULTS[-1][3]

# The original's shapes that need another place (a bent body, the hair on its way up) or another
# piece (an open mouth): hash of the original's points, kind, piece, rows of 4
POSES = (
    (0x78fa11eb, "torso", "torso", ((0.9667, -0.0167, -0.0188, -0.0017), (0.0125, 0.9458, -0.2012, -0.0047), (0.0219, 0.2009, 0.9457, -0.0494))),
    (0x77d79a5e, "torso", "torso", ((0.9666, 0.0042, -0.0265, -0.0004), (-0.0007, 0.9588, 0.1260, 0.1115), (0.0268, -0.1259, 0.9584, 0.0574))),
    (0x3c878e46, "hair_left", "hair_left", ((0.8084, -0.0761, 0.4657, -0.4259), (-0.0643, 0.8974, 0.2583, -0.3909), (-0.4675, -0.2551, 0.7698, -0.7294))),
    (0x9b814857, "hair_left", "hair_left", ((0.8736, -0.1801, 0.2838, -0.2298), (0.1302, 0.9099, 0.1767, -0.3078), (-0.3099, -0.1255, 0.8743, -0.8477))),
    (0x15cdd8d7, "hair_left", "hair_left", ((0.5760, 0.2991, 0.6744, -0.6934), (-0.3807, 0.8534, -0.0533, -0.0860), (-0.6319, -0.2415, 0.6469, -0.6148))),
    (0xcf2476fb, "hair_left", "hair_left", ((0.4705, 0.3539, 0.7276, -0.7566), (-0.4803, 0.7995, -0.0783, -0.0558), (-0.6512, -0.3340, 0.5836, -0.5391))),
    (0x241e268a, "hair_right", "hair_right", ((0.8913, 0.0539, -0.2807, 0.2262), (0.0114, 0.9118, 0.2112, -0.3458), (0.2856, -0.2046, 0.8676, -0.8307))),
    (0x58f5559b, "hair_right", "hair_right", ((0.9053, 0.1541, -0.1809, 0.1126), (-0.1335, 0.9193, 0.1150, -0.2463), (0.1966, -0.0855, 0.9111, -0.8874))),
    (0x5e8118c7, "hair_right", "hair_right", ((0.8366, -0.2276, -0.3528, 0.3420), (0.2498, 0.9020, 0.0105, -0.1587), (0.3375, -0.1035, 0.8669, -0.8478))),
    (0x2c4e6429, "hair_right", "hair_right", ((0.1884, -0.7960, -0.4549, 0.5576), (0.4456, 0.4854, -0.6648, 0.5566), (0.8013, -0.0827, 0.4766, -0.4901))),
    (0x0b0e8cb3, "head", "head_open", HEAD),
    (0xdca20628, "head", "head_open", HEAD),
    (0x564dfe4b, "head", "head_open", HEAD),
    (0x7ab13be2, "head", "head_open", HEAD),
)


class Level:
    """A level of the console: its bytes and the places in it that are pointers into it."""

    def __init__(self, disc, name):
        with open(in_folder(disc, name + ".lvl"), "rb") as file:
            self.data = file.read()
        with open(in_folder(disc, name + ".ptr"), "rb") as file:
            table = file.read()
        count, = struct.unpack_from(">I", table, 0)
        self.pointers = {}
        for i in range(count):
            _, place = struct.unpack_from(">II", table, 4 + 8 * i)
            if place + 8 <= len(self.data):
                self.pointers[place + 4] = self.word(place + 4) + 4

    def word(self, place):
        return struct.unpack_from(">I", self.data, place)[0]

    def half(self, place):
        return struct.unpack_from(">H", self.data, place)[0]

    def halves(self, place, count):
        return struct.unpack_from(">%dH" % count, self.data, place)

    def floats(self, place, count):
        return struct.unpack_from(">%df" % count, self.data, place)

    def models(self):
        """The objects of one skinned mesh, in the file's order."""
        for place in sorted(self.pointers):
            if any(place + k not in self.pointers for k in (-12, -8, 4)):
                continue
            types, elements = self.pointers[place], self.pointers[place + 4]
            points, count = self.halves(place + 20, 2) if place + 24 <= len(self.data) else (0, 0)
            if count != 2 or not 0 < points < 10000 or types + 4 > len(self.data) or elements + 4 not in self.pointers or elements not in self.pointers:
                continue
            if self.halves(types, 2) == (TRIANGLE_ELEMENT, BONE_ELEMENT):
                yield place


def read_model(level, place):
    """points, normals, uvs, triangles [(3 points, 3 uvs)], the strongest bone of each point"""
    count = level.half(place + 20)
    points = [level.floats(level.pointers[place - 12] + 12 * i, 3) for i in range(count)]
    normals = [level.floats(level.pointers[place - 8] + 12 * i, 3) for i in range(count)]
    elements = level.pointers[place + 4]
    mesh, skin = level.pointers[elements], level.pointers[elements + 4]
    faces, face_uvs = level.pointers[mesh + 12], level.pointers[mesh + 16]
    used = level.pointers[mesh + 36]
    uvs = [level.floats(level.pointers[mesh + 24] + 8 * i, 2) for i in range(level.half(mesh + 6))]
    triangles = [(tuple(level.half(used + 2 * i) for i in level.halves(faces + 6 * k, 3)), level.halves(face_uvs + 6 * k, 3))
                 for k in range(level.half(mesh + 4))]
    weights, bones = level.pointers[skin], {}
    for i in range(level.half(skin + 8)):
        entry = weights + 8 * i
        influences = level.pointers[entry]
        bones[level.half(entry + 4)] = max((level.half(influences + 4 * k), level.data[influences + 4 * k + 2])
                                           for k in range(level.data[entry + 6]))[1]
    return points, normals, uvs, triangles, bones


def outline(texels, width, box):
    """the convex outline around the drawn texels' centres in a box; empty: all of it is a hole"""
    left, top, right, bottom = box
    points = [(x + 0.5, y + 0.5) for x in range(left, right) for y in range(top, bottom) if texels[y * width + x] is not None]
    halves = []
    for row in (points, points[::-1]):
        half = []
        for point in row:
            while len(half) > 1 and cross(half[-2], half[-1], point) <= 0:
                half.pop()
            half.append(point)
        halves.append(half[:-1])
    return halves[0] + halves[1] if len(points) > 2 else []


def cross(a, b, c):
    return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])


def clipped(polygon, corners):
    """the part of a polygon in a triangle, both turning the same way"""
    for a, b in zip(corners, corners[1:] + corners[:1]):
        kept = []
        for p, q in zip(polygon, polygon[1:] + polygon[:1]):
            side_p, side_q = cross(a, b, p), cross(a, b, q)
            if side_p >= 0:
                kept.append(p)
            if side_p * side_q < 0:
                ratio = side_p / (side_p - side_q)
                kept.append(tuple(v + ratio * (w - v) for v, w in zip(p, q)))
        polygon = kept
    return polygon


def cut_band(texture, box):
    """the texture with the black band around a drawing in a box, and the holes in it, as one hole"""
    width, height, texels = texture
    left, top, right, bottom = box
    dark = {(x, y) for x in range(left, right) for y in range(top, bottom)
            if texels[y * width + x] is None or sum(texels[y * width + x]) < NEARLY_BLACK}
    band = set()
    while dark:
        group, edge = set(), [dark.pop()]
        while edge:
            x, y = edge.pop()
            group.add((x, y))
            near = {(x + i, y + j) for i in (-1, 0, 1) for j in (-1, 0, 1)} & dark
            dark -= near
            edge.extend(near)
        # dark spots in the drawing are smaller
        band = max(band, group, key=len)
    return width, height, [None if (i % width, i // width) in band else texel for i, texel in enumerate(texels)]


def cut_pupils(model, texture):
    """the model with its pupils only where the texture is drawn"""
    points, normals, uvs, triangles, bones = model
    width, height, texels = texture
    points, normals, uvs, bones, kept = list(points), list(normals), list(uvs), dict(bones), []
    left, top, right, bottom = PUPILS
    shape = outline(texels, width, PUPILS)
    for corners, corner_uvs in triangles:
        flat = [(uvs[i][0] * width, uvs[i][1] * height) for i in corner_uvs]
        if not all(left - 1 <= x <= right + 1 and top - 1 <= y <= bottom + 1 for x, y in flat):
            kept.append((corners, corner_uvs))
            continue
        area = cross(*flat)
        part = clipped(shape, flat if area > 0 else flat[::-1])
        first, first_uv = len(points), len(uvs)
        for point in part:
            shares = [cross(flat[(i + 1) % 3], flat[(i + 2) % 3], point) / area for i in range(3)]
            bones[len(points)] = bones.get(corners[0], 0)
            for rows in (points, normals):
                rows.append(tuple(sum(share * rows[i][k] for share, i in zip(shares, corners)) for k in range(3)))
            uvs.append((point[0] / width, point[1] / height))
        for i in range(1, len(part) - 1):
            turn = (0, i, i + 1) if area > 0 else (0, i + 1, i)
            kept.append((tuple(first + k for k in turn), tuple(first_uv + k for k in turn)))
    return points, normals, uvs, kept, bones


def color_565(value):
    return (value >> 11) * 255 // 31, (value >> 5 & 63) * 255 // 63, (value & 31) * 255 // 31


def read_texture(path, index):
    """width, height, colours of a CMPR texture; None: a hole"""
    with open(path, "rb") as file:
        data = file.read()
    _, count, table = struct.unpack_from(">III", data, 0)
    if index >= count:
        sys.exit("%s has no texture %d" % (path, index))
    header, = struct.unpack_from(">I", data, table + 8 * index)
    height, width, kind, place = struct.unpack_from(">HHII", data, header)
    if kind != CMPR or width % 8 or height % 8:
        sys.exit("%s: texture %d is not the expected one: is this the American disc?" % (path, index))
    texels = [None] * (width * height)
    for block in range(width * height // 16):
        big = block // 4
        left = big % (width // 8) * 8 + block % 2 * 4
        top = big // (width // 8) * 8 + block % 4 // 2 * 4
        first, second, bits = struct.unpack_from(">HHI", data, place + 8 * block)
        a, b = color_565(first), color_565(second)
        if first > second:
            colors = a, b, tuple((2 * x + y) // 3 for x, y in zip(a, b)), tuple((x + 2 * y) // 3 for x, y in zip(a, b))
        else:
            colors = a, b, tuple((x + y) // 2 for x, y in zip(a, b)), None
        for i in range(16):
            texels[(top + i // 4) * width + left + i % 4] = colors[bits >> 30 - 2 * i & 3]
    return width, height, texels


def write_skin(name, texture, pieces):
    parts = [(0, *row) for row in DEFAULTS] + [(points_hash, kind, piece, 0.0, rows) for points_hash, kind, piece, rows in POSES]
    return write_pieces(name, [texture], {part: (*piece, 0) for part, piece in pieces.items()}, parts)


def write_character(name, textures, colors, body, sounds):
    heard, events, in_moves = sounds
    return pack_file(name, (
        (b"TEXT", texture_section(textures)), (b"LOOK", body_moves.look_section([color for color, _ in colors])),
        (b"BODY", body_moves.body_section(body.model)), (b"MOVE", body_moves.move_section(body.moves)),
        (b"STAT", body_moves.state_section(arena_body.state_table())),
        (b"SNDS", body_sounds.sound_section(heard)), (b"SEVT", body_sounds.event_section(events)), (b"MSND", body_sounds.move_sound_section(in_moves)), *arena_body.follow_sections(body)))


def level_path(mode):
    name = arena_sound.LEVELS[mode]
    return "%sbin/%s/%s" % (mode, name, name.lower())


def files_read():
    """the disc's files that are read"""
    files = [PODIUM + ".tpl"] + [path + end for path in (PODIUM, *map(level_path, arena_sound.LEVELS)) for end in (".lvl", ".ptr")]
    for _, _, character, _, _ in CHARACTERS:
        for mode, of in ((arena_body.RACE, arena_body.LENDERS.get(character, character)), (arena_body.BATTLE, character)):
            files += ["%sbin/Anim/%s" % (mode, name % of) for name in ("ani%d.lvl", "key%dkf.lvl")]
            files.append("%sbin/World/Sound/%d.hxd" % (mode, arena_sound.BANKS[of]))
    return list(dict.fromkeys(files))


def main():
    disc, folder = given_folders(__doc__)
    if not os.path.isfile(in_folder(disc, PODIUM + ".lvl")):
        sys.exit("%s is not the disc's folder: there is no %s.lvl in it" % (disc, PODIUM))
    missing = [name for name in files_read() if not os.path.isfile(in_folder(disc, name))]
    if missing:
        sys.exit("%s does not have the whole disc: %s is not there (files missing: %d)" % (disc, missing[0], len(missing)))
    run(lambda: convert(disc, folder), "the disc's files are not as expected: is this the American disc, and was all of it extracted?")


def convert(disc, folder):
    check_own_skins(folder, [row[:2] for row in (*SKINS, *CHARACTERS)])
    level = Level(disc, PODIUM)
    models = [(place, read_model(level, place)) for place in level.models()]
    places = {(len(model[0]), len(model[3])): place for place, model in models}
    by_size = {(len(model[0]), len(model[3])): model for _, model in models}
    if RAYMAN not in by_size or RAYMAN_SHOUTING not in by_size:
        sys.exit("Rayman is not where he is on the American disc")
    textures = in_folder(disc, PODIUM + ".tpl")
    os.makedirs(folder, exist_ok=True)
    for file_name, name, index in SKINS:
        texture = read_texture(textures, index)
        pieces = {**cut_pieces(cut_pupils(by_size[RAYMAN], texture), BONE_PART), "head_open": cut_pieces(cut_pupils(by_size[RAYMAN_SHOUTING], texture), BONE_PART)["head"]}
        save(skin_path(folder, file_name), write_skin(name, texture, pieces),
             "%d pieces, %d triangles" % (len(pieces), sum(len(piece[3]) for piece in pieces.values())))
    levels = {mode: Level(disc, level_path(mode)) for mode in arena_sound.LEVELS}
    for file_name, name, character, size, colors in CHARACTERS:
        if size not in places:
            sys.exit("%s is not where he is on the American disc" % name)
        lender = arena_body.LENDERS.get(character)
        body = arena_body.Body(disc, level, places[size], character, next((places[row[3]] for row in CHARACTERS if row[2] == lender), None))
        sounds = arena_sound.character_sounds(disc, character, levels, body)
        drawn = [read_texture(textures, texture) for _, texture in colors]
        if character in WINGS:
            drawn = [cut_band(texture, WINGS[character]) for texture in drawn]
        save(skin_path(folder, file_name),
             write_character(name, drawn, colors, body, sounds),
             "%d triangles, %d moves, %d colours, %d sounds" % (size[1], len(body.moves), len(colors), len(sounds[0])))


if __name__ == "__main__":
    main()
