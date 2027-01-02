#!/usr/bin/env python3
"""Make the Hoodlum, a character for Rayman 2, from your own copy of Rayman 3 (PC).

  python3 tools/rayman3_character.py GAME [USER_DIR]

GAME      the folder Rayman 3 is installed in (the one with Gamedatabin in it); only read
USER_DIR  the folder the port's ubi.ini is in; default: $RAYMAN2_USER_DIR, else where the port keeps it on this
          system. With a portable.txt that is the game folder: give it here

Writes a file for each of HOODLUMS below in USER_DIR/Skins, which Port Options then lists as one character with three
skins. He has his own moves and sounds and does as Rayman does where he has none. The models, moves, sounds and textures
are Ubisoft's: the files are for the owner of the game and not to be passed on.

The file is described in tools/skin_file.py.
"""
import os
import sys

if sys.version_info < (3, 8):
    sys.exit("this needs Python 3.8 or newer, this is %d.%d" % sys.version_info[:2])

import body_moves
import rayman3_hoodlum
import rayman3_sound
from rayman3_files import Level, Moves, archives_of, convert_game, find_models, read_texture
from skin_file import check_own_skins, pack_file, save, skin_path, texture_section

# Each file: its name, his name, the level his meshes are in, the points and triangles of his body and of his gun, and
# what the menu lists, each with the texture of his body. One whose name ends in HOODLUM is a skin of that character
HOODLUMS = (
    ("hoodlum", "HOODLUM", rayman3_hoodlum.LEVEL, (282, 534), (68, 122), (("NORMAL", "cagsniper_elite"), ("ORANGE", "cagsniper"))),
    ("hoodlum_beret", "BERET HOODLUM", "wood_50", (308, 566), (130, 236), (("BERET", "cagsniper2"),)),
)
BALLOON = 48, 92
GUN_TEXTURE, BALLOON_TEXTURE = "cagsniper_gun", "cag_ballon"
# A look is one texture: those of his body, his gun and his balloon lie in it here (left, top, width, height), each with
# its edge repeated around it
SHEET, EDGE = (1024, 512), 16
PLACES = (16, 16, 256, 256), (320, 16, 256, 256), (624, 16, 128, 128)


def on_sheet(textures):
    """one texture with those of a list in it, each at its place"""
    across, down = SHEET
    texels = [(0, 0, 0)] * (across * down)
    for (width, height, own), (left, top, *size) in zip(textures, PLACES):
        if [width, height] != size:
            raise ValueError("a texture of %d by %d, which has another size" % (width, height))
        for y in range(-EDGE, height + EDGE):
            row = own[width * max(0, min(height - 1, y)):][:width]
            start = (top + y) * across + left
            texels[start - EDGE:start + width + EDGE] = [row[0]] * EDGE + row + [row[-1]] * EDGE
    return across, down, texels


def with_uvs_on_sheet(mesh, place):
    """the mesh with its UVs where its texture lies on the sheet"""
    points, normals, uvs, *rest = mesh
    start, size = place[:2], place[2:]
    if not all(-EDGE < value * of < of + EDGE for uv in uvs for value, of in zip(uv, size)):
        raise ValueError("a texture that goes round")
    return (points, normals, [tuple((first + value * of) / whole for value, first, of, whole in zip(uv, start, size, SHEET)) for uv in uvs], *rest)


def write_character(name, looks, textures, body, sounds):
    return pack_file(name, (
        (b"TEXT", texture_section(textures)), (b"LOOK", body_moves.look_section(looks)),
        (b"BODY", body_moves.body_section(body.model)), (b"MOVE", body_moves.move_section(body.moves)),
        (b"STAT", body_moves.state_section(rayman3_hoodlum.state_table())),
        *rayman3_sound.sections(sounds), *rayman3_hoodlum.follow_sections(body)))


def meshes_of(data, name, *sizes):
    """those of a body, his gun and his balloon in a level, with their UVs on the sheet"""
    level = Level(data, name)
    places = find_models(level, sizes, sizes[1:])
    if len(places) != len(sizes):
        raise ValueError("the Hoodlum of %s is not as he is known" % name)
    return [with_uvs_on_sheet(rayman3_hoodlum.read_mesh(level, places[size]), place) for size, place in zip(sizes, PLACES)]


def convert(data, folder):
    check_own_skins(folder, [own[:2] for own in HOODLUMS])
    archives = archives_of(data)
    level = Level(data, rayman3_hoodlum.LEVEL)
    moves = Moves(level)
    sounds, others = None, [read_texture(archives, texture) for texture in (GUN_TEXTURE, BALLOON_TEXTURE)]
    files = []
    for file_name, name, own_level, body_size, gun_size, looks in HOODLUMS:
        body = rayman3_hoodlum.Body(moves, *meshes_of(data, own_level, body_size, gun_size, BALLOON))
        # their moves come from the same frames, so they sound the same
        sounds = sounds or rayman3_sound.Sounds(data, level, moves).of_body(body)
        sheets = [on_sheet([read_texture(archives, texture), *others]) for _, texture in looks]
        files.append((file_name, write_character(name, [look for look, _ in looks], sheets, body, sounds),
                      "%d triangles, %d moves, %d sounds" % (len(body.model[3]), len(body.moves), len(sounds[0]))))
    os.makedirs(folder, exist_ok=True)
    for file_name, *what in files:
        save(skin_path(folder, file_name), *what)


def files_read():
    levels = dict.fromkeys((rayman3_hoodlum.LEVEL, *(own[2] for own in HOODLUMS)))
    return (*(level + "/" + level + end for level in levels for end in (".lvl", ".ptr")), *rayman3_sound.files_read())


def main():
    convert_game(__doc__, files_read(), convert)


if __name__ == "__main__":
    main()
