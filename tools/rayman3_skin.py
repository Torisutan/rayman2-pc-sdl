#!/usr/bin/env python3
"""Make skins for Rayman from your own copy of Rayman 3 (PC).

  python3 tools/rayman3_skin.py GAME [USER_DIR]

GAME      the folder Rayman 3 is installed in (the one with Gamedatabin in it); only read
USER_DIR  the folder the port's ubi.ini is in; default: $RAYMAN2_USER_DIR, else where the port keeps it on this
          system. With a portable.txt that is the game folder: give it here

Writes a file for each of SKINS below in USER_DIR/Skins, which Port Options then lists: Rayman as he is in Rayman 3
and in three of his suits, in Rayman 2's moves. The models and textures are Ubisoft's: the files are for the owner
of the game and not to be passed on.

The file is described in tools/skin_file.py.
"""
import os
import sys

if sys.version_info < (3, 8):
    sys.exit("this needs Python 3.8 or newer, this is %d.%d" % sys.version_info[:2])

from rayman3_files import BONE_ELEMENT, TRIANGLE_ELEMENT, Level, archives_of, convert_game, find_models, read_texture
from skin_file import check_own_skins, cut_pieces, save, skin_path, write_pieces

# points and triangles of his body, his shadow's included
BODY = 1134, 1908
# Each skin: file, name in the menu, the body's texture, the hands' points and triangles, their texture.
# The game's files call the suits by what they do: the fist, the grapnel and the tornado
SKINS = (
    ("rayman3", "RAYMAN 3", "rayman", (188, 466), "rayman"),
    ("rayman3_vortex", "VORTEX", "raybody_tornado", (298, 680), "rayhands_tornado"),
    # "Heavy Metal Fist" is one letter too long for the menu
    ("rayman3_metalfist", "METAL FIST", "raybody_forcefist", (412, 978), "rayhands_forcefist"),
    ("rayman3_lockjaw", "LOCKJAW", "raybody_grappin", (350, 840), "rayhands_grappin"),
)

# Which part of him a bone moves; hands and feet: one of the two, the game mirrors it. The cords of his hood go with the torso
BONE_PART = {**dict.fromkeys((0, 1, 2, 3, 4, 12, 13), "torso"), 6: "foot", 16: "foot", 11: "head", 14: "head",
             8: "hair_left", 10: "hair_left", 7: "hair_right", 9: "hair_right"}
HAND_BONE_PART = {2: "hand", 4: "hand", 6: "hand"}

# The points of his upper teeth, which his nose hides: without them the head has no more triangles than the game takes
UPPER_TEETH = range(628, 656)
# His jaw, and where it goes when he shouts in Rayman 3
JAW, JAW_OPEN = 14, (0.0, 0.03, -0.1)

# Rayman 2's scarf has nothing in its place, as he wears a hood: a triangle too small to be seen
NOTHING = ([(0.0, 0.0, 0.0), (0.001, 0.0, 0.0), (0.0, 0.001, 0.0)], [(0.0, 0.0, 1.0)] * 3, [(0.0, 0.0)] * 3, [(0, 1, 2, 0, 1, 2)])
UNTURNED = (1.0, 0.0, 0.0, 0.0), (0.0, 1.0, 0.0, 0.0), (0.0, 0.0, 1.0, 0.0)

# Where a piece lies in the original part's place: kind, piece, size of the original part, rows of 4. Torso, hand and
# foot from a least-squares fit of the two surfaces; the hair is where it is on his own head while Rayman 2's stands
HEAD = (1.0, 0.0, 0.0, 0.0), (0.0, 1.0, 0.0, -0.1746), (0.0, 0.0, 1.0, -0.5052)
DEFAULTS = (
    ("torso", "torso", 0.98, ((0.9095, -0.0194, -0.0161, 0.0126), (0.0169, 0.9006, -0.1283, 0.0324), (0.0186, 0.1280, 0.9006, -0.1573))),
    ("hand", "hand", 0.79, ((0.0938, -0.9209, -0.1666, 0.1713), (-0.9340, -0.1027, 0.0418, -0.4418), (-0.0591, 0.1613, -0.9247, 0.0115))),
    ("foot", "foot", 0.92, ((0.1040, 0.9122, -0.1343, -0.1194), (-0.9214, 0.1080, 0.0200, -0.2150), (0.0353, 0.1311, 0.9179, 0.8251))),
    ("hair_left", "hair_left", 0.85, ((0.9137, 0.4065, 0.0, -0.0564), (-0.4035, 0.9069, -0.1218, -0.1448), (-0.0495, 0.1113, 0.9926, -1.1027))),
    ("hair_right", "hair_right", 0.66, ((0.9238, -0.3829, -0.0065, 0.0399), (0.3830, 0.9236, 0.0161, -0.3147), (-0.0002, -0.0174, 0.9998, -1.0717))),
    ("scarf", "nothing", 0.36, UNTURNED),
    ("head", "head", 1.07, HEAD),
)

# The original's shapes that need another place or another piece, as in tools/arena_skin.py
POSES = (
    (0x78fa11eb, "torso", "torso", ((0.9078, -0.0515, -0.0314, 0.0139), (0.0378, 0.8545, -0.3102, 0.0068), (0.0472, 0.3082, 0.8548, -0.2596))),
    (0x77d79a5e, "torso", "torso", ((0.9082, -0.0330, -0.0413, 0.0162), (0.0328, 0.9092, -0.0068, 0.0520), (0.0416, 0.0053, 0.9089, -0.1444))),
    (0x3c878e46, "hair_left", "hair_left", ((0.8149, 0.3414, 0.4685, -0.5490), (-0.4521, 0.8802, 0.1449, -0.4276), (-0.3629, -0.3299, 0.8715, -0.8694))),
    (0x9b814857, "hair_left", "hair_left", ((0.9267, 0.2410, 0.2885, -0.3204), (-0.2656, 0.9629, 0.0484, -0.3351), (-0.2661, -0.1215, 0.9563, -1.0125))),
    (0x15cdd8d7, "hair_left", "hair_left", ((0.4229, 0.6370, 0.6445, -0.8445), (-0.7370, 0.6556, -0.1644, -0.0498), (-0.5273, -0.4054, 0.7467, -0.7242))),
    (0xcf2476fb, "hair_left", "hair_left", ((0.2951, 0.6531, 0.6973, -0.9137), (-0.8109, 0.5572, -0.1787, -0.0118), (-0.5053, -0.5127, 0.6941, -0.6365))),
    (0x241e268a, "hair_right", "hair_right", ((0.8938, -0.3453, -0.2864, 0.3331), (0.4148, 0.8791, 0.2347, -0.5400), (0.1707, -0.3286, 0.9289, -0.9201))),
    (0x58f5559b, "hair_right", "hair_right", ((0.9504, -0.2546, -0.1786, 0.1862), (0.2792, 0.9515, 0.1299, -0.4367), (0.1368, -0.1734, 0.9753, -1.0118))),
    (0x5e8118c7, "hair_right", "hair_right", ((0.7162, -0.5938, -0.3670, 0.5061), (0.6452, 0.7636, 0.0237, -0.2988), (0.2663, -0.2537, 0.9299, -0.9507))),
    (0x2c4e6429, "hair_right", "hair_right", ((-0.1650, -0.8554, -0.4910, 0.7883), (0.6607, 0.2737, -0.6989, 0.6189), (0.7323, -0.4397, 0.5199, -0.4947))),
    (0x0b0e8cb3, "head", "head_open", HEAD),
    (0xdca20628, "head", "head_open", HEAD),
    (0x564dfe4b, "head", "head_open", HEAD),
    (0x7ab13be2, "head", "head_open", HEAD),
)


def read_model(level, place):
    """points, normals, uvs, triangles [(3 points, 3 uvs)], the strongest bone of each point, the jaw's share in each"""
    count, pointers = level.half(place + 20), level.pointers
    points, normals = ([level.floats(pointers[place - k] + 12 * i, 3) for i in range(count)] for k in (16, 12))
    kinds = level.halves(pointers[place], level.half(place + 22))
    elements = {}
    for i, kind in enumerate(kinds):
        # the first one with triangles is his; after it comes his shadow's
        elements.setdefault(kind, pointers[pointers[place + 4] + 4 * i])
    mesh, skin = elements[TRIANGLE_ELEMENT], elements[BONE_ELEMENT]
    uvs = [level.floats(pointers[mesh + 24] + 8 * i, 2) for i in range(level.half(mesh + 6))]
    triangles = [(level.halves(pointers[mesh + 12] + 6 * k, 3), level.halves(pointers[mesh + 16] + 6 * k, 3)) for k in range(level.half(mesh + 4))]
    bones, jaw = {}, {}
    for i in range(level.half(skin + 8)):
        entry = pointers[skin] + 8 * i
        shares = [(level.half(pointers[entry] + 4 * k), level.data[pointers[entry] + 4 * k + 2]) for k in range(level.data[entry + 6])]
        bones[level.half(entry + 4)] = max(shares)[1]
        jaw[level.half(entry + 4)] = sum(share for share, bone in shares if bone == JAW) / 65535
    return points, normals, uvs, triangles, bones, jaw


def without(model, left_out):
    """the model without the triangles on some of its points"""
    points, normals, uvs, triangles, *rest = model
    return (points, normals, uvs, [face for face in triangles if face[0][0] not in left_out], *rest)


def shouting(model):
    """the model with its mouth open"""
    points, *rest, jaw = model
    return ([tuple(x + jaw.get(i, 0.0) * by for x, by in zip(point, JAW_OPEN)) for i, point in enumerate(points)], *rest)


def pieces_of(body, hands, hands_texture):
    """every piece with the number of its texture, which is 0 for the body's"""
    pieces = {**cut_pieces(body[:5], BONE_PART), "head_open": cut_pieces(shouting(body), BONE_PART)["head"], "nothing": NOTHING}
    return {**{part: (*piece, 0) for part, piece in pieces.items()}, "hand": (*cut_pieces(hands[:5], HAND_BONE_PART)["hand"], hands_texture)}


def convert(data, folder):
    check_own_skins(folder, [row[:2] for row in SKINS])
    level = Level(data)
    sizes = [BODY] + [row[3] for row in SKINS]
    places = find_models(level, sizes)
    missing = [size for size in sizes if size not in places]
    if missing:
        sys.exit("Rayman is not as he is known in %s: is this Rayman 3 for the PC? (no model of %d points and %d triangles)" % (data, *missing[0]))
    archives = archives_of(data)
    parts = [(0, *row) for row in DEFAULTS] + [(points_hash, kind, piece, 0.0, rows) for points_hash, kind, piece, rows in POSES]
    body = without(read_model(level, places[BODY]), UPPER_TEETH)
    os.makedirs(folder, exist_ok=True)
    for file_name, name, texture, hands, hands_texture in SKINS:
        textures = list(dict.fromkeys((texture, hands_texture)))
        pieces = pieces_of(body, read_model(level, places[hands]), textures.index(hands_texture))
        save(skin_path(folder, file_name), write_pieces(name, [read_texture(archives, texture) for texture in textures], pieces, parts),
             "%d pieces, %d triangles" % (len(pieces), sum(len(piece[3]) for piece in pieces.values())))


def main():
    convert_game(__doc__, (), convert)


if __name__ == "__main__":
    main()
