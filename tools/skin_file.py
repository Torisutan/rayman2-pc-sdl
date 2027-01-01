"""The skin files (*.r2skin) that the tools for other games' characters write, and where the port looks for them.

The file, little-endian: "R2SK", version, number of sections, CRC-32 of all that follows. A section
is a name of four letters, its size, its data (padded to 4 bytes). A reader skips those it does not know:
  NAME  what the menu shows
  TEXT  count; each: width, height, RGBA texels (alpha 0: a hole), the first row where v is 0
  PIEC  count; each: points, UVs, triangles, texture; points, normals, UVs, triangles (3 points, 3 UVs)
  PART  count; each: hash of the original's points (0: any of its kind), kind, piece (-1: keep the
        original), size of the original (0: not looked at), the piece's place as 3 rows of 4
  LOOK  count; each entry of the menu: its name in 16 bytes, its shape (0); it has the texture of its own number
A character with its own body has these in place of PIEC and PART, BODY before MOVE:
  BODY  points, UVs, triangles, matrices; points, normals, UVs; for each point 3 matrices, a zero byte
        and 3 weights; triangles (3 points, 3 UVs)
  MOVE  count; each: frames, flags (1: goes round), frames a second, speed over the ground (0: none);
        then for every frame of every move each matrix as 3 rows of 4, the first the whole mesh's
  STAT  count; for each state of Rayman's family: move, height added
  BONE  (after MOVE) the move in whose first frame it stands at rest, number of limbs, sizes (GLI_tdstSkinSizes in
        GLI/GLI_skinfile.h); for each matrix: the bone it hangs on (255: none, the waist), how it turns, flags, a zero
        byte, its joint in the model; each limb: arm or leg (0, 1), side, bones, a zero byte, 4 places for them
  FOLW  (after STAT and BONE) count; each, in order: a state in which the body does as Rayman does, by its bones
        (GLI/GLI_raymoves.c). Who cannot read it has the move of STAT
  FORM  (after MOVE; not in the files made here) count; each part of the body with more than one shape: first point,
        points, shapes, the shape in which nothing of it is seen (255: none), 1 when it changes as in the rest move,
        a shape for each of the six kinds of GLI/GLI_skinfile.h (255: as at rest), the points and the normals of each
        shape; then for every frame of every move the shape of each part, a byte
and, when the character has sounds, SNDS before SEVT:
  SNDS  count; each: samples (an even number), 1 when it goes round, the samples (16 bits, 22050 a second)
  SEVT  count; each: the number of a sound event of Rayman, volume (to 127), sounds (0: silence), 6 places for
        them, of which one is played each time
  MSND  (after MOVE) count; each: move, frame, what it is (1: a step, not in water; 2: a wait's, not heard every time),
        volume, sounds, 6 places for them: what is heard when the move gets to the frame
"""
import os
import struct
import sys
import zlib

VERSION = 1
# of a piece: GLI_C_lSmoothMaxFaces in GLI/GLI_smooth.h
MAX_TRIANGLES = 768
KIND = {"torso": 1, "hand": 2, "foot": 3, "hair_left": 4, "hair_right": 5, "scarf": 6, "head": 7}


def in_folder(folder, name):
    """
    Where a file of another game is, whatever letters of its name are capitals: extracted folders differ in that (TRIBebin),
    and Linux takes it for another name. One that is not there keeps the name asked for
    """
    path = folder
    for part in name.replace("\\", "/").split("/"):
        if not os.path.exists(os.path.join(path, part)) and os.path.isdir(path):
            part = next((entry for entry in sorted(os.listdir(path)) if entry.lower() == part.lower()), part)
        path = os.path.join(path, part)
    return path


def cut_pieces(model, bone_part):
    """part name: (points, normals, uvs, triangles) with indices of its own. bone_part: which part a bone moves; None: not wanted"""
    points, normals, uvs, triangles, bones = model
    groups = {}
    for corners, corner_uvs in triangles:
        parts = [bone_part.get(bones.get(i, 0)) for i in corners]
        # the left strand is closed at the roots with points of the right one
        if "hair_left" in parts and "hair_right" in parts:
            part = "hair_left"
        else:
            part = max(set(parts), key=lambda name: (parts.count(name), name == "head", str(name)))
        groups.setdefault(part, []).append((corners, corner_uvs))
    groups.pop(None, None)
    pieces = {}
    for part, faces in groups.items():
        used = sorted({i for corners, _ in faces for i in corners})
        used_uvs = sorted({i for _, corners in faces for i in corners})
        where, where_uv = {p: i for i, p in enumerate(used)}, {p: i for i, p in enumerate(used_uvs)}
        pieces[part] = ([points[i] for i in used], [normals[i] for i in used], [uvs[i] for i in used_uvs],
                        [tuple(where[i] for i in corners) + tuple(where_uv[i] for i in corner_uvs) for corners, corner_uvs in faces])
    return pieces


def fill_holes(texels, width, height):
    """RGBA; a hole is not seen (alpha 0) and has the colour beside it, which the edge of the drawing is mixed with"""
    alpha = [0 if texel is None else 255 for texel in texels]
    texels, holes = list(texels), [i for i, texel in enumerate(texels) if texel is None]
    while holes:
        filled = {}
        for i in holes:
            x, y = i % width, i // width
            near = [texels[v * width + u] for u, v in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)) if 0 <= u < width and 0 <= v < height]
            near = [color for color in near if color is not None]
            if near:
                filled[i] = tuple(sum(c) // len(near) for c in zip(*near))
        if not filled:
            sys.exit("a texture without a colour")
        for i, color in filled.items():
            texels[i] = color
        holes = [i for i in holes if i not in filled]
    return b"".join(bytes((*color, seen)) for color, seen in zip(texels, alpha))


def pack_file(name, sections):
    sections = ((b"NAME", name.encode("latin-1")), *sections)
    body = b"".join(kind + struct.pack("<I", len(data)) + data + bytes(-len(data) % 4) for kind, data in sections)
    return b"R2SK" + struct.pack("<III", VERSION, len(sections), zlib.crc32(body)) + body


def texture_section(textures):
    return struct.pack("<I", len(textures)) + b"".join(struct.pack("<2I", width, height) + fill_holes(texels, width, height) for width, height, texels in textures)


def write_pieces(name, textures, pieces, parts):
    """
    pieces: name: (points, normals, uvs, triangles, the number of its texture). parts: for each of Rayman's the hash of
    its points, its kind, the piece in its place, its size and the piece's place as 3 rows of 4
    """
    names = sorted(pieces)
    piece_data = struct.pack("<I", len(names))
    for part in names:
        points, normals, uvs, faces, texture = pieces[part]
        if len(faces) > MAX_TRIANGLES:
            raise ValueError("%s has %d triangles, the game takes %d" % (part, len(faces), MAX_TRIANGLES))
        piece_data += struct.pack("<4I", len(points), len(uvs), len(faces), texture)
        for rows, form in ((points, "<3f"), (normals, "<3f"), (uvs, "<2f"), (faces, "<6H")):
            piece_data += b"".join(struct.pack(form, *row) for row in rows)
    part_data = struct.pack("<I", len(parts))
    for points_hash, kind, piece, size, rows in parts:
        part_data += struct.pack("<IIif12f", points_hash, KIND[kind], names.index(piece), size, *(value for row in rows for value in row))
    return pack_file(name, ((b"TEXT", texture_section(textures)), (b"PIEC", piece_data), (b"PART", part_data)))


def skin_path(folder, file_name):
    return os.path.join(folder, file_name + ".r2skin")


def check_own_skins(folder, skins):
    """a skin of the player's own may have the name of one of these files; skins: the file and the name of each"""
    for file_name, name in skins:
        path = skin_path(folder, file_name)
        if not os.path.exists(path):
            continue
        with open(path, "rb") as file:
            start = file.read(24 + len(name))
        if start[16:] != b"NAME" + struct.pack("<I", len(name)) + name.encode("latin-1"):
            sys.exit("%s is another skin than the one this makes: move it or give it another name first" % path)


def save(path, data, what):
    try:
        with open(path + ".new", "wb") as file:
            file.write(data)
        os.replace(path + ".new", path)
    except BaseException:
        if os.path.exists(path + ".new"):
            os.remove(path + ".new")
        raise
    print("%s: %d bytes, %s" % (path, len(data), what))


def default_user_dir():
    given = os.environ.get("RAYMAN2_USER_DIR")
    if given:
        return given
    # as GAM/GAM_userdir.c and LNX_System.c have it
    if sys.platform == "win32":
        folder = windows_documents()
    elif sys.platform == "darwin":
        folder = os.path.expanduser("~/Library/Application Support")
    else:
        folder = os.environ.get("XDG_CONFIG_HOME", "")
        # the directory specification: a path that is not absolute counts as not set
        if not folder.startswith("/"):
            folder = os.path.expanduser("~/.config")
    return os.path.join(folder, "UbiSoft", "Rayman 2")


def windows_documents():
    import winreg
    with winreg.OpenKey(winreg.HKEY_CURRENT_USER, r"Software\Microsoft\Windows\CurrentVersion\Explorer\User Shell Folders") as key:
        return os.path.expandvars(winreg.QueryValueEx(key, "Personal")[0])


def given_folders(usage):
    """the two arguments of a tool: the other game's folder, and where the skins go for the user folder"""
    if len(sys.argv) not in (2, 3):
        sys.exit(usage)
    # a folder's name may not fit the console's characters
    sys.stdout.reconfigure(errors="backslashreplace")
    # on Windows the \ that ends a quoted folder takes the quote with it
    game, *user_dir = [folder.rstrip('"') if sys.platform == "win32" else folder for folder in sys.argv[1:]]
    return game, os.path.join(user_dir[0] if user_dir else default_user_dir(), "Skins")


def run(convert, unexpected):
    """what goes wrong is told in a sentence; unexpected: the one for files that are not what the tool knows"""
    try:
        convert()
    except OSError as error:
        sys.exit("cannot read or write a file: %s" % error)
    except KeyboardInterrupt:
        sys.exit("stopped: the files named above are whole")
    except (struct.error, IndexError, KeyError, ValueError, ArithmeticError) as error:
        sys.exit("%s (%s: %s)" % (unexpected, type(error).__name__, error))
