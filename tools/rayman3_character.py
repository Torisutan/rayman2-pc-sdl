#!/usr/bin/env python3
"""Make the Hoodlum with the hat, a character for Rayman 2, from your own copy of Rayman 3 (PC).

  python3 tools/rayman3_character.py GAME [USER_DIR]

GAME      the folder Rayman 3 is installed in (the one with Gamedatabin in it); only read
USER_DIR  the folder the port's ubi.ini is in; default: $RAYMAN2_USER_DIR, else where the port keeps it on this
          system. With a portable.txt that is the game folder: give it here

Writes one file in USER_DIR/Skins, which Port Options then lists. He has his own moves and sounds and does as Rayman does
where he has none. The model, moves, sounds and textures are Ubisoft's: the file is for the owner of the game and not to be
passed on.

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

# The Hoodlum: file, his name, what the menu lists him as
HOODLUM = "hoodlum", "HOODLUM", "NORMAL"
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


def write_character(name, look, texture, body, sounds):
    return pack_file(name, (
        (b"TEXT", texture_section([texture])), (b"LOOK", body_moves.look_section([look])),
        (b"BODY", body_moves.body_section(body.model)), (b"MOVE", body_moves.move_section(body.moves)),
        (b"STAT", body_moves.state_section(rayman3_hoodlum.state_table())),
        *rayman3_sound.sections(sounds), *rayman3_hoodlum.follow_sections(body)))


def convert(data, folder):
    check_own_skins(folder, [HOODLUM[:2]])
    archives = archives_of(data)
    level = Level(data, rayman3_hoodlum.LEVEL)
    meshes = rayman3_hoodlum.BODY, rayman3_hoodlum.GUN, rayman3_hoodlum.BALLOON
    places = find_models(level, [size for size, _ in meshes], [size for size, _ in meshes[1:]])
    if len(places) != len(meshes):
        raise ValueError("the Hoodlum is not as he is known")
    moves = Moves(level)
    parts = [with_uvs_on_sheet(rayman3_hoodlum.read_mesh(level, places[size]), place) for (size, _), place in zip(meshes, PLACES)]
    body = rayman3_hoodlum.Body(moves, *parts)
    sounds = rayman3_sound.Sounds(data, level, moves).of_body(body)
    file_name, name, look = HOODLUM
    os.makedirs(folder, exist_ok=True)
    save(skin_path(folder, file_name), write_character(name, look, on_sheet([read_texture(archives, texture) for _, texture in meshes]), body, sounds),
         "%d triangles, %d moves, %d sounds" % (len(body.model[3]), len(body.moves), len(sounds[0])))


def files_read():
    level = rayman3_hoodlum.LEVEL
    return (*(level + "/" + level + end for end in (".lvl", ".ptr")), *rayman3_sound.files_read())


def main():
    convert_game(__doc__, files_read(), convert)


if __name__ == "__main__":
    main()
