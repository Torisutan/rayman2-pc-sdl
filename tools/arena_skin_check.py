#!/usr/bin/env python3
"""Check tools/arena_skin.py on small shapes made here, without the disc.

  python3 tools/arena_skin_check.py

Exit code 0 when every check holds.
"""
import contextlib
import io
import math
import ntpath
import os
import re
import struct
import sys
import tempfile
import types
import unittest
import unittest.mock
import zlib

import arena_body
import arena_borrow
import arena_skin
import arena_sound
import body_bones
import body_limbs
import body_matrix
import body_moves
import body_sounds
import skin_file

WIDTH = HEIGHT = 128
LEFT, TOP, RIGHT, BOTTOM = arena_skin.PUPILS


def disc_texture(radius):
    """a disc in the pupils' square, a hole around it, colour elsewhere"""
    middle = (LEFT + RIGHT) / 2, (TOP + BOTTOM) / 2
    texels = [(1, 2, 3)] * (WIDTH * HEIGHT)
    for y in range(TOP, BOTTOM):
        for x in range(LEFT, RIGHT):
            if math.hypot(x + 0.5 - middle[0], y + 0.5 - middle[1]) > radius:
                texels[y * WIDTH + x] = None
    return WIDTH, HEIGHT, texels


def eye():
    """a square of the size of its texels in the plane z = 0, of two triangles, and a triangle elsewhere"""
    corners = (LEFT, TOP), (RIGHT, TOP), (RIGHT, BOTTOM), (LEFT, BOTTOM), (0, 0), (9, 0), (0, 9)
    points = [(float(x), float(y), 0.0) for x, y in corners]
    uvs = [(x / WIDTH, y / HEIGHT) for x, y in corners]
    faces = [(0, 1, 2), (0, 3, 2), (4, 5, 6)]
    return points, [(0.0, 0.0, 1.0)] * len(points), uvs, [(face, face) for face in faces], {i: 15 for i in range(len(points))}


def area(points, face):
    return arena_skin.cross(*(points[i] for i in face)) / 2


class Pupils(unittest.TestCase):
    def test_cut_to_the_disc(self):
        points, normals, uvs, triangles, bones = arena_skin.cut_pupils(eye(), disc_texture(8.0))
        cut = [face for face, _ in triangles if face != (4, 5, 6)]
        self.assertEqual(len(triangles), len(cut) + 1)
        self.assertAlmostEqual(sum(abs(area(points, face)) for face in cut), math.pi * 64, delta=20)
        # the two halves turned different ways and still do
        self.assertTrue(any(area(points, face) > 0 for face in cut) and any(area(points, face) < 0 for face in cut))
        for face, face_uvs in triangles:
            for i, j in zip(face, face_uvs):
                self.assertAlmostEqual(points[i][0], uvs[j][0] * WIDTH, places=6)
                self.assertAlmostEqual(points[i][1], uvs[j][1] * HEIGHT, places=6)
                self.assertAlmostEqual(normals[i][2], 1.0)
                self.assertEqual(bones[i], 15)

    def test_one_hole_leaves_none(self):
        self.assertEqual([face for face, _ in arena_skin.cut_pupils(eye(), disc_texture(0.0))[3]], [(4, 5, 6)])


class Band(unittest.TestCase):
    def test_the_black_around_a_drawing_is_a_hole_and_a_dark_spot_in_it_is_not(self):
        black, colour = (0, 0, 0), (200, 100, 50)
        rows = ("........", ".######.", ".#oooo .", ".#o#oo#.", ".#oooo#.", ".######.", "........", "#.......")
        texels = [{"#": black, "o": colour, ".": colour, " ": None}[mark] for row in rows for mark in row]
        width, height, cut = arena_skin.cut_band((8, 8, texels), (1, 1, 7, 6))
        self.assertEqual((width, height), (8, 8))
        holes = {i for i, texel in enumerate(cut) if texel is None}
        ring = {y * 8 + x for y in range(1, 6) for x in range(1, 7) if x in (1, 6) or y in (1, 5)}
        self.assertEqual(holes, ring)
        self.assertEqual([cut[3 * 8 + 3], cut[7 * 8]], [black, black])


class File(unittest.TestCase):
    def test_holes_stay_and_get_a_colour(self):
        texels = skin_file.fill_holes([None, (9, 8, 7), None, None], 2, 2)
        self.assertEqual(texels, bytes((9, 8, 7, 0, 9, 8, 7, 255)) + bytes((9, 8, 7, 0)) * 2)
        with self.assertRaises(SystemExit):
            skin_file.fill_holes([None] * 4, 2, 2)

    def test_sections_are_padded_and_summed(self):
        data = skin_file.pack_file("ABCDE", ((b"TEST", b"xyz"),))
        self.assertEqual(struct.unpack_from("<4sIII", data), (b"R2SK", 1, 2, zlib.crc32(data[16:])))
        self.assertEqual(data[16:], b"NAME" + struct.pack("<I", 5) + b"ABCDE\0\0\0" + b"TEST" + struct.pack("<I", 3) + b"xyz\0")

    def test_every_entry_of_the_menu_has_a_name_the_game_takes(self):
        for _, name, _, _, colors in arena_skin.CHARACTERS:
            for entry in [name] + [color for color, _ in colors]:
                self.assertRegex(entry, r"^[A-Z0-9 ]{1,15}$")
            self.assertEqual(body_moves.look_section([color for color, _ in colors])[:20],
                             struct.pack("<I16s", len(colors), colors[0][0].encode()))


class UserFolder(unittest.TestCase):
    def folder(self, system, **variables):
        with unittest.mock.patch.object(skin_file.sys, "platform", system), \
             unittest.mock.patch.dict(skin_file.os.environ, {"HOME": "/home/me", "USERPROFILE": "/home/me", **variables}, clear=True):
            return skin_file.default_user_dir().replace("\\", "/")

    def test_it_is_where_the_game_looks(self):
        self.assertEqual(self.folder("darwin"), "/home/me/Library/Application Support/UbiSoft/Rayman 2")
        self.assertEqual(self.folder("linux"), "/home/me/.config/UbiSoft/Rayman 2")
        self.assertEqual(self.folder("linux", XDG_CONFIG_HOME="/conf"), "/conf/UbiSoft/Rayman 2")
        self.assertEqual(self.folder("linux", XDG_CONFIG_HOME="conf"), "/home/me/.config/UbiSoft/Rayman 2")
        with unittest.mock.patch.object(skin_file, "windows_documents", lambda: "C:/Docs"):
            self.assertEqual(self.folder("win32"), "C:/Docs/UbiSoft/Rayman 2")

    def test_documents_that_windows_keeps_elsewhere(self):
        registry = types.SimpleNamespace(HKEY_CURRENT_USER=1, OpenKey=lambda root, path: contextlib.nullcontext(path),
                                         QueryValueEx=lambda key, name: (r"%USERPROFILE%\OneDrive\Documents", 2))
        with unittest.mock.patch.dict(skin_file.sys.modules, winreg=registry), unittest.mock.patch.object(skin_file.os, "path", ntpath):
            self.assertEqual(self.folder("win32", USERPROFILE="C:\\Users\\Zo\u00eb"), "C:/Users/Zo\u00eb/OneDrive/Documents/UbiSoft/Rayman 2")

    def test_a_folder_that_is_given_wins(self):
        for system in ("darwin", "linux", "win32"):
            self.assertEqual(self.folder(system, RAYMAN2_USER_DIR="/mine"), "/mine")


class Messages(unittest.TestCase):
    """what goes wrong at the player's is told in a sentence"""

    def told(self, disc, *user_dir, convert=arena_skin.convert):
        with unittest.mock.patch.object(arena_skin.sys, "argv", ["arena_skin.py", disc, *user_dir]), \
             unittest.mock.patch.object(arena_skin.sys, "stdout", io.TextIOWrapper(io.BytesIO(), "cp1252")), \
             unittest.mock.patch.object(arena_skin, "convert", convert), self.assertRaises(SystemExit) as end:
            arena_skin.main()
        return end.exception.code

    def disc(self, folder, names):
        for name in names:
            path = os.path.join(folder, name)
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "wb") as file:
                file.write(b"\0" * 8)
        return folder

    def test_another_folder(self):
        with tempfile.TemporaryDirectory() as folder:
            self.assertIn("is not the disc's folder", self.told(folder))

    def test_half_a_disc(self):
        with tempfile.TemporaryDirectory() as folder:
            names = arena_skin.files_read()
            self.disc(folder, [name for name in names if name != names[-1]])
            self.assertIn("%s is not there (files missing: 1)" % names[-1], self.told(folder))

    def test_files_of_another_disc(self):
        with tempfile.TemporaryDirectory() as folder:
            self.assertIn("American disc", self.told(self.disc(folder, arena_skin.files_read()), os.path.join(folder, "user")))

    def test_files_of_zeros(self):
        def divided(disc, folder):
            return 1 / 0
        with tempfile.TemporaryDirectory() as folder:
            self.assertIn("American disc", self.told(self.disc(folder, arena_skin.files_read()), folder, convert=divided))

    def test_files_that_are_cut_off(self):
        def cut_off(disc, folder):
            struct.unpack(">I", b"")
        with tempfile.TemporaryDirectory() as folder:
            self.assertIn("all of it extracted", self.told(self.disc(folder, arena_skin.files_read()), folder, convert=cut_off))

    def test_no_place_to_write(self):
        def refused(disc, folder):
            raise PermissionError(13, "Permission denied", folder)
        with tempfile.TemporaryDirectory() as folder:
            self.assertIn("Permission denied", self.told(self.disc(folder, arena_skin.files_read()), folder, convert=refused))

    def test_a_quote_windows_leaves_behind(self):
        def name_it(disc, folder):
            print("\u0416")
            sys.exit((disc, folder))
        with tempfile.TemporaryDirectory() as folder, unittest.mock.patch.object(arena_skin.sys, "platform", "win32"):
            self.disc(folder, arena_skin.files_read())
            self.assertEqual(self.told(folder + '"', "user", convert=name_it), (folder, os.path.join("user", "Skins")))


class Files(unittest.TestCase):
    def test_a_folder_is_found_whatever_its_capitals(self):
        with tempfile.TemporaryDirectory() as folder:
            path = os.path.join(folder, "TRIBebin", "Anim")
            os.makedirs(path)
            with open(os.path.join(path, "ani8.lvl"), "wb"):
                pass
            found = skin_file.in_folder(folder, "TRIBEbin/Anim/ANI8.lvl")
            self.assertTrue(os.path.isfile(found))
            # as a system that sees the difference has to be asked
            with unittest.mock.patch.object(skin_file.os.path, "exists", lambda path: False):
                self.assertEqual(skin_file.in_folder(folder, "TRIBEbin/Anim/ANI8.lvl"), os.path.join(path, "ani8.lvl"))
            self.assertEqual(skin_file.in_folder(folder, "FISHbin/none.lvl"), os.path.join(folder, "FISHbin", "none.lvl"))

    def test_a_skin_of_the_players_own_stays(self):
        with tempfile.TemporaryDirectory() as folder:
            path = os.path.join(folder, "globox.r2skin")
            for name, kept in (("GLOBOX", False), ("GLOBOX 2", True), ("MINE", True)):
                with open(path, "wb") as file:
                    file.write(skin_file.pack_file(name, ()))
                if kept:
                    with self.assertRaises(SystemExit) as end:
                        skin_file.check_own_skins(folder, [("globox", "GLOBOX")])
                    self.assertIn(path, end.exception.code)
                else:
                    skin_file.check_own_skins(folder, [("globox", "GLOBOX")])

    def test_a_file_that_cannot_be_finished_leaves_the_old_one(self):
        with tempfile.TemporaryDirectory() as folder, contextlib.redirect_stdout(io.StringIO()):
            path = os.path.join(folder, "a.r2skin")
            skin_file.save(path, b"old", "")
            for error in (OSError, KeyboardInterrupt):
                with unittest.mock.patch.object(skin_file.os, "replace", side_effect=error), self.assertRaises(error):
                    skin_file.save(path, b"new", "")
                self.assertEqual(os.listdir(folder), ["a.r2skin"])
            with open(path, "rb") as file:
                self.assertEqual(file.read(), b"old")
            skin_file.save(path, b"new", "")
            with open(path, "rb") as file:
                self.assertEqual(file.read(), b"new")

    def sections(self, data):
        found, place = [], 16
        while place < len(data):
            size, = struct.unpack_from("<I", data, place + 4)
            found.append((data[place:place + 4].decode(), data[place + 8:place + 8 + size]))
            place += 8 + size + -size % 4
        return found

    def test_a_character_is_written_as_the_format_says(self):
        rows = lambda first: [(first + i, first + i + 0.25, first + i + 0.5) for i in range(4)]
        pose = lambda by: [tuple((by + 10 * bone + i, 0.0, 0.0, 1.0) for i in range(3)) for bone in range(2)]
        model = rows(0), rows(20), [(0.5, 0.25)] * 3, [((0, 1, 2), (0, 2, 1))], [[(1, 0.75), (0, 0.25)]] * 4, [((0, 0, 0), NO_TURN)]
        moves = [("a", body_moves.LOOPS | body_moves.STANDS, [pose(0), pose(1)], 2.5), ("b", 0, [pose(2)], 0.0)]
        body = types.SimpleNamespace(model=(*model[:3], [face[0] + face[1] for face in model[3]], *model[4:]), moves=moves)
        sounds = [([1, -2], False)], [(7, 100, [0])], [(1, 0, body_sounds.FOOT, 45, [0])]
        with unittest.mock.patch.object(arena_body, "follow_sections", return_value=((b"BONE", bytes(4)), (b"FOLW", bytes(4)))):
            data = arena_skin.write_character("ME", [(8, 8, [(1, 2, 3)] * 64)], [("RED", 0)], body, sounds)
        self.assertEqual(struct.unpack_from("<III", data, 4), (1, 11, zlib.crc32(data[16:])))
        found = self.sections(data)
        self.assertEqual([kind for kind, _ in found], "NAME TEXT LOOK BODY MOVE STAT SNDS SEVT MSND BONE FOLW".split())
        found = dict(found)
        self.assertEqual(struct.unpack_from("<4I", found["BODY"]), (4, 3, 1, 2))
        place = 16 + 4 * 24 + 3 * 8
        self.assertEqual(struct.unpack_from("<4B3f", found["BODY"], place), (1, 0, 0, 0, 0.75, 0.25, 0.0))
        self.assertEqual(struct.unpack_from("<6H", found["BODY"], place + 4 * 16), (0, 1, 2, 0, 2, 1))
        # two frames that go round; what else the converter knows of a move is not for the game
        self.assertEqual(struct.unpack_from("<I2I2f2I2f", found["MOVE"]), (2, 2, 1, 30.0, 2.5, 1, 0, 30.0, 0.0))
        self.assertEqual(struct.unpack_from("<f", found["MOVE"], 36 + 2 * 96), (2.0,))
        self.assertEqual(len(found["MOVE"]), 36 + 3 * 96)
        self.assertEqual(struct.unpack_from("<IIf", found["STAT"]), (312, *arena_body.state_table()[0]))


class Bones(unittest.TestCase):
    """a waist on the ground's middle with a chest and a head; an arm of three bones with a finger, and a loose foot with a toe"""
    LIMBS = (body_limbs.Limb((3, 4, 5), (6,)), body_limbs.Limb((7, 8), foot=True, hangs=False))
    TRUNK = body_bones.Trunk(1, 2, 9, {0: 1, 2: 1, 9: 2}, (9,))
    JOINTS = ((0, 0, 1.0), (0, 0, 1.5), (-0.3, 0, 1.5), (-0.7, 0, 1.5), (-1.1, 0, 1.5), (-1.3, 0, 1.5), (-0.2, 0, 0.1), (-0.2, -0.2, 0.0), (0, 0, 2.0))

    def setUp(self):
        axes = ((1, 0, 0), (0, 1, 0), (0, 0, 1))
        points = [(0, -0.1 * i, 1.57) for i in range(5)] + [(-1.3, -3, 1.57)]
        self.model = points, [], [], [], [[(2, 1.0)]] * 5 + [[(6, 1.0)]], [(tuple(-value for value in joint), axes) for joint in self.JOINTS]
        self.pose = [tuple(axis + (0.0,) for axis in axes)] * (len(self.JOINTS) + 1)

    def test_each_bone_hangs_on_the_one_before(self):
        limbs = [body_bones.in_the_game(limb) for limb in self.LIMBS]
        self.assertEqual(limbs[1].bones, (7,))
        self.assertEqual(body_bones.fathers_of(self.TRUNK, limbs, 10), [1, body_bones.NO_FATHER, 1, 2, 3, 4, 5, 1, 7, 2])

    def test_a_bone_that_hangs_on_nothing_is_an_error(self):
        with self.assertRaises(ValueError):
            body_bones.fathers_of(self.TRUNK._replace(hangs={0: 1, 2: 1}), self.LIMBS, 10)

    def test_the_sizes_are_those_of_who_stands_there(self):
        above, least, reach, legs, to_waist, stride, _, lift, _, behind, back, side, _, _ = body_bones.sizes_of(
            self.model, self.pose, self.TRUNK, [body_bones.in_the_game(limb) for limb in self.LIMBS])
        self.assertAlmostEqual(above, 1.0 - body_bones.RAYMANS_TORSO)
        self.assertAlmostEqual(least, 1.0)
        self.assertAlmostEqual(reach, 0.8)
        self.assertAlmostEqual(legs, 0.9 / body_bones.RAYMANS_TORSO)
        self.assertAlmostEqual(to_waist, 1.3)
        self.assertAlmostEqual(stride, 0.9 / body_bones.RAYMANS_TORSO)
        self.assertAlmostEqual(lift, 0.1)
        # the belly and not the finger far ahead, without its foremost point
        self.assertAlmostEqual(behind, body_bones.BARREL_HALF - body_bones.PRESSED + 0.3)
        self.assertGreater(back, behind)
        self.assertGreater(side, body_bones.BARREL_RADIUS)

    def test_the_sections_are_as_the_format_says(self):
        body = types.SimpleNamespace(model=self.model, trunk=self.TRUNK, limbs=self.LIMBS, moves=[("walk", 0, [], 0.0), ("idle", 0, [self.pose], 0.0)])
        (bone, bones), (follow, states) = arena_body.follow_sections(body)
        self.assertEqual((bone, follow), (b"BONE", b"FOLW"))
        self.assertEqual(struct.unpack_from("<2I", bones), (1, 2))
        self.assertEqual(len(bones), 8 + 14 * 4 + 10 * 16 + 2 * 8)
        self.assertEqual(struct.unpack_from("<4B3f", bones, 64 + 16), (body_bones.NO_FATHER, body_bones.AS_TORSO, 0, 0, 0.0, 0.0, 1.0))
        self.assertEqual(bones[64 + 9 * 16:][:3], bytes((2, body_bones.AS_HEAD, body_bones.IDLES)))
        self.assertEqual(bones[64 + 10 * 16:], bytes((0, 0, 3, 0, 3, 4, 5, 0, 1, 0, 1, 0, 7, 0, 0, 0)))
        count, *listed = struct.unpack("<%dI" % (len(states) // 4), states)
        self.assertEqual((count, listed), (len(listed), sorted(set(listed))))

    def test_palms_are_on_a_barrel_once_the_game_has_turned_the_forearm(self):
        palm, forearm = (0.0, 0.0, -1.0), body_bones.FOREARM
        pose = body_bones.with_palms_in(self.model, self.pose, self.LIMBS, {5: palm})
        turn = body_matrix.turn_to((-1.0, 0.0, 0.0), forearm)
        looks = body_matrix.moved(turn, body_matrix.moved(body_matrix.split(pose[5])[0], palm))
        # his right hand, which is at x < 0
        self.assertGreater(looks[0], 0.99)
        places = body_limbs.places_of(pose, (4, 5), body_limbs.rest_of(self.model))
        for place, joint in zip((places[4], places[5]), self.JOINTS[3:5]):
            for a, b in zip(place, joint):
                self.assertAlmostEqual(a, b)
        self.assertEqual(pose[:5] + pose[7:], self.pose[:5] + self.pose[7:])

    def test_who_has_open_hands_follows_from_a_move_of_its_own(self):
        body = types.SimpleNamespace(model=self.model, trunk=self.TRUNK, limbs=self.LIMBS, moves=[("idle", 0, [self.pose], 0.0)])
        body.moves.append(arena_body.hold_of(self.model, body.moves[0], self.LIMBS, {5: (0.0, 0.0, -1.0)}))
        (_, bones), _ = arena_body.follow_sections(body)
        self.assertEqual(struct.unpack_from("<I", bones), (1,))
        for character, palms in arena_body.PALMS.items():
            self.assertEqual(set(palms), {limb.bones[-1] for limb in arena_body.LIMBS[character] if not limb.foot})

    def test_nobody_flies_where_rayman_has_no_propeller(self):
        flies = {state for name, _, text in arena_body.STATES if name in ("fly_start", "fly", "fly_end") for state in body_moves.states_in(text)}
        self.assertLessEqual({22, 23, 24, 25, 26, 27}, flies)
        self.assertFalse(flies & {89, 90, 91, 263})

    def test_everyone_can_follow_rayman(self):
        """every bone of each of them hangs on another, as the game wants it"""
        self.assertEqual(set(arena_body.TRUNKS), set(arena_body.LIMBS))
        for character, trunk in arena_body.TRUNKS.items():
            limbs = [body_bones.in_the_game(limb) for limb in arena_body.LIMBS[character] if limb.bones[0] not in trunk.still]
            count = 1 + len(trunk.hangs) + sum(len(limb.bones + limb.along) for limb in limbs)
            fathers = body_bones.fathers_of(trunk, limbs, count)
            self.assertEqual(fathers.count(body_bones.NO_FATHER), 1)
            for bone in range(count):
                steps = 0
                while fathers[bone] != body_bones.NO_FATHER:
                    bone, steps = fathers[bone], steps + 1
                    self.assertLess(steps, count)
            self.assertTrue(all(len(limb.bones) <= 4 for limb in limbs))

    def test_what_follows_has_a_move_of_its_own_too(self):
        """for a game without Rayman's animations"""
        self.assertEqual(len(arena_body.state_table()), body_moves.RAYMAN_STATES)
        followed = list(body_moves.states_in(body_bones.FOLLOWED))
        self.assertEqual(len(followed), len(set(followed)))

    def test_everyone_has_limbs(self):
        self.assertEqual(set(arena_body.LIMBS), set(arena_body.SHOTS))
        for limbs in arena_body.LIMBS.values():
            bones = [bone for limb in limbs for bone in limb.bones + limb.along]
            self.assertEqual(len(bones), len(set(bones)))


class Moves(unittest.TestCase):
    def test_who_rides_sits(self):
        """the state a body has on a mount whose animations are not known"""
        source = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Rayman2.exe", "include", "GLI", "GLI_raymoves.h")
        with open(source, encoding="utf-8") as file:
            state = int(re.search(r"#define GLI_C_lWaterState\s+(\d+)", file.read()).group(1))
        self.assertEqual(arena_body.move_names()[arena_body.state_table()[state][0]], "slide")

    def test_no_character_dribbles(self):
        names = [move[0] for move in arena_body.MOVES]
        table = arena_body.state_table()
        self.assertEqual({names[table[state][0]] for state in range(295, 312)}, {"wait"})

    def test_a_shot_keeps_the_way_he_goes(self):
        """what the game does in each state was measured in the game"""
        names = arena_body.move_names()
        table = arena_body.state_table()
        for state, name in ((190, "aim_idle"), (193, "throw_idle"), (194, "follow_idle"), (255, "throw_again_idle"), (129, "idle"), (251, "throw_run"),
                            (216, "throw_strafe"), (218, "throw_strafe_left"), (222, "throw_strafe_right"), (226, "throw_back"), (213, "throw_fall"),
                            (275, "throw_fly"), (197, "throw_ledge")):
            self.assertEqual(names[table[state][0]], name, state)

    def test_every_shot_is_used(self):
        names = arena_body.move_names()
        self.assertEqual(len(names), len(set(names)))
        self.assertEqual({names[number] for number, _ in arena_body.state_table()} & set(names[len(arena_body.MOVES):]), set(names[len(arena_body.MOVES):]))

    def test_the_ball_leaves_in_the_middle_of_the_throw(self):
        for length in (1, 16, 24, 49):
            for shot_length, leaves in ((11, 6), (8, 4), (12, 2)):
                parts = body_moves.shot_frames(length, shot_length, leaves)
                self.assertEqual([part[0] for part in parts], ["aim"] + list(body_moves.SHOT_PARTS))
                _, throw, follow, *_ = (part[2] for part in parts)
                self.assertEqual(throw[min(leaves, body_moves.SHOT_LEAVES)], leaves)
                self.assertEqual((follow[-1], sorted(throw + follow)), (shot_length - 1, throw + follow))
                self.assertTrue(all(len(under) == len(over) and set(under) <= set(range(length)) for _, under, over in parts))

    def test_the_legs_go_on_during_shots(self):
        under = [frame for _, frames, _ in body_moves.shot_frames(16, 11, 6)[1:] for frame in frames]
        self.assertTrue(all((after - before) % 16 <= 2 for before, after in zip(under, under[1:] + under[:1])))

    def test_only_the_shots_own_channels_are_laid_over(self):
        one = (1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0)
        base = {2: (one, "root"), 3: (one, "head"), 4: (one, "leg")}, {3: 2, 4: 2}
        shot = {2: (one, "shot's root"), 3: (one, "shot's head"), 9: (one, "none")}, {3: 4, 9: 2}
        self.assertEqual(body_moves.laid_over(*base, *shot), ({2: (one, "root"), 3: (one, "shot's head"), 4: (one, "leg")}, {3: 4, 4: 2}))
        self.assertEqual(body_moves.laid_over(*base, *shot, still=[3]), base)

    def test_a_shot_keeps_the_size_of_who_is_blown_up(self):
        half, turned = ((0.5, 0.0, 0.0), (0.0, 0.5, 0.0), (0.0, 0.0, 0.5)), ((0.0, -1.0, 0.0), (1.0, 0.0, 0.0), (0.0, 0.0, 1.0))
        base, shot = ({3: (half, (0.0, 0.0, 1.0))}, {3: 2}), ({3: (turned, (0.0, 0.0, 9.0))}, {3: 2})
        self.assertAlmostEqual(body_moves.size_of(half), 0.5)
        local, _ = body_moves.laid_over(*base, *shot, sizes={2: 2.0})
        self.assertEqual(local[3], (((0.0, -0.5, 0.0), (0.5, 0.0, 0.0), (0.0, 0.0, 0.5)), (0.0, 0.0, 1.0)))
        self.assertEqual(body_moves.laid_over(*base, *shot, sizes={2: 1.0})[0], shot[0])

    def test_the_arm_and_the_trunk_hold(self):
        self.assertEqual(body_moves.what_holds(6, {6: 0, 0: 4, 4: 14, 5: 14, 3: 14, 14: 2, 12: 2}), [6, 0, 4, 14])

    def test_the_hand_that_holds_on_stays_at_one_place(self):
        points, weights = [(0.0, 0.0, 0.0), (0.0, 0.0, 2.0), (5.0, 0.0, 0.0)], [[(1, 1.0)], [(1, 0.7), (0, 0.3)], [(0, 1.0)]]
        model = points, None, None, None, weights, None
        at = lambda x, y, z: [(1.0, 0.0, 0.0, x), (0.0, 1.0, 0.0, y), (0.0, 0.0, 1.0, z)]
        held = body_moves.held_at(model, [[at(0, 0, 0), at(0, 0, 0)], [at(1, 2, 3), at(1, 2, 3)]], 1, (1.0, 1.0, 1.0))
        for pose in held:
            hand, other, body = body_limbs.posed(points, weights, pose)
            for value, wanted in zip(hand + other + body, (1, 1, 0, 1, 1, 2, 6, 1, 0)):
                self.assertAlmostEqual(value, wanted)
        self.assertEqual(set(arena_body.GRIPS), set(arena_body.SHOTS))

    def test_every_race_number_is_used_once(self):
        for numbers in arena_body.RACE_NUMBERS.values():
            self.assertEqual((len(numbers), len(set(numbers))), (len(arena_body.RACE_MOVES),) * 2)

    def test_battles_stand_in_for_every_race_move(self):
        self.assertLess(set(arena_body.BATTLES_ONLY), {move[0] for move in arena_body.MOVES if move[1] == arena_body.RACE})
        self.assertEqual(set(arena_body.LENDERS), set(arena_body.SHOTS) - set(arena_body.RACE_NUMBERS))

    def test_the_wait_ends_in_rests(self):
        idle, wait = ("idle", body_moves.LOOPS, ["i", "j"], 0.0), ("wait", 0, ["w"], 0.0)
        self.assertEqual(body_moves.with_rests([idle, wait]), [idle, ("wait", body_moves.LOOPS, ["w"] + ["i", "j"] * body_moves.RESTS, 0.0)])



NO_TURN = ((1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0))


class Borrowed(unittest.TestCase):
    """a body of 23 bones along a line, and a lender of 17"""

    def setUp(self):
        self.bones = [((-0.1 * i, 0.0, -0.05 * i), NO_TURN) for i in range(23)]
        for hip, knee, foot, _ in arena_borrow.LEGS:
            for bone, height in ((hip, 0.0), (knee, -0.3), (foot, -0.45)):
                self.bones[bone - 1] = (-0.1, 0.0, -height), NO_TURN
        self.lenders = [((0.0, 0.0, -0.1 * i), NO_TURN) for i in range(17)]
        self.still = [tuple(row + (0.0,) for row in NO_TURN)] * 18

    def assert_pose(self, pose, wanted):
        for rows, goal in zip(pose, wanted):
            for row, other in zip(rows, goal):
                for a, b in zip(row, other):
                    self.assertAlmostEqual(a, b, places=1)

    def test_who_stands_still_stays_as_he_was_made(self):
        self.assert_pose(arena_borrow.carried_over(self.bones, self.lenders, [self.still])[0], [tuple(row + (0.0,) for row in NO_TURN)] * 24)

    def test_a_move_of_the_whole_body_is_his_too(self):
        up = [tuple(row + (place,) for row, place in zip(NO_TURN, (0.0, 0.0, 2.0)))]
        self.assert_pose(arena_borrow.carried_over(self.bones, self.lenders, [up * 18])[0], up * 24)

    def test_every_bone_has_one_of_the_lender(self):
        mapped = [bone for bone, _, _ in arena_borrow.TREE] + [bone for leg in arena_borrow.LEGS for bone in leg[:3]]
        self.assertEqual(sorted(mapped), list(range(1, 24)))
        self.assertTrue(all(holder == 0 or holder in mapped[:i] for i, (_, holder, _) in enumerate(arena_borrow.TREE)))

    def test_a_leg_bends_ahead_and_reaches_no_farther_than_it_is_long(self):
        knee, foot = arena_borrow.knee_of((0, 0, 1), (0, 0, 0.5), 0.3, 0.3, (0, -1, 0))
        self.assertLess(knee[1], -0.1)
        self.assertAlmostEqual(math.dist(knee, foot), 0.3)
        self.assertAlmostEqual(math.dist(arena_borrow.knee_of((0, 0, 1), (0, 0, -5), 0.3, 0.3, (0, -1, 0))[1], (0, 0, 1)), 0.6, places=2)


def resource(kind, number, data, links=()):
    return kind.encode() + b"\0", number, data, links


def bank_file(resources):
    """a bank with these: class, number, data, links"""
    data, index = bytearray(4), b"XDNI" + struct.pack(">2I", 2, len(resources))
    for kind, number, body, links in resources:
        index += struct.pack(">I", len(kind)) + kind + struct.pack(">6I", *number, len(data), len(body), 0, len(links))
        index += b"".join(struct.pack(">2I", *link) for link in links) + struct.pack(">I", 0)
        data += body
    data[:4] = struct.pack(">I", len(data))
    return bytes(data) + index


def wave_file(count, blocks, rate=32000, loops=0, factors=(0,) * 16):
    channel = struct.pack(">3I2H3I", count, 0, rate, loops, 0, 2, 0, 2) + struct.pack(">16h", *factors)
    channel += bytes(96 - len(channel)) + blocks
    return b"head" + b"FFIR" + bytes(4) + b"EVAW tmf" + bytes(4) + struct.pack(">2H3I", 4, 1, rate, 0, 0) + b"atad" + struct.pack(">I", len(channel)) + channel


class Sounds(unittest.TestCase):
    def test_a_channel_is_decoded(self):
        """a block's scale, then a sum with the last two samples"""
        block = bytes((0x04, 0x1F, 0x70, 0, 0, 0, 0, 0))
        self.assertEqual(arena_sound.decoded(wave_file(14, block)[48:]), (32000, [16, -16, 112] + [0] * 11, False))
        kept = arena_sound.decoded(wave_file(14, bytes((0x14, 0x10, 0, 0, 0, 0, 0, 0)), factors=(0, 0, 2048) + (0,) * 13)[48:])[1]
        self.assertEqual(kept, [16] * 14)
        self.assertEqual(arena_sound.decoded(wave_file(14, bytes((0x0F, 0x79, 0, 0, 0, 0, 0, 0)))[48:])[1][:2], [32767, -32768])
        with self.assertRaises(ValueError):
            arena_sound.decoded(wave_file(15, block)[48:])

    def test_a_bank_leads_from_an_event_to_its_waves(self):
        name = b"Play_X\0"
        event = struct.pack(">I", 8) + bytes(20) + struct.pack(">I", len(name)) + name
        wave = wave_file(14, bytes(8), loops=1)
        file = bank_file([resource("CEventResData", (1, 1), event, [(1, 2)]), resource("CProgramResData", (1, 2), b"", [(2, 1), (1, 2), (2, 2), (2, 1), (9, 9)]),
                          resource("CGCWaveFileIdObjFL", (2, 1), wave), resource("CGCWaveFileIdObjFL", (2, 2), wave)])
        with tempfile.TemporaryDirectory() as folder:
            path = os.path.join(folder, "0.hxd")
            with open(path, "wb") as out:
                out.write(file)
            bank = arena_sound.ArenaBank(path)
            self.assertEqual(bank.events(), {"Play_X": (1, 1)})
            self.assertEqual(bank.waves((1, 1)), [(2, 1), (2, 2)])
            self.assertEqual(bank.wave((2, 1)), (32000, [0] * 14, True))
            with open(path, "wb") as out:
                out.write(struct.pack(">I", 4) + b"none" + bytes(8))
            with self.assertRaises(ValueError):
                arena_sound.ArenaBank(path)

    def test_the_rate_changes_and_the_tone_stays(self):
        tone = [10000 * math.sin(2 * math.pi * 500 * i / 32000) for i in range(6400)]
        for loops in (False, True):
            out = body_sounds.at_rate(tone, 32000, loops)
            self.assertEqual(len(out), 4410)
            for i in range(200, 4200, 37):
                self.assertAlmostEqual(out[i], 10000 * math.sin(2 * math.pi * 500 * i / body_sounds.RATE), delta=30)
        self.assertEqual(len(body_sounds.at_rate(tone[:33], 32000, False)) % 2, 0)

    def test_a_sound_is_made_as_loud_as_it_can_be(self):
        even = body_sounds.levelled([100, -100] * 2000)
        self.assertEqual(max(even), body_sounds.LOUDEST)
        self.assertEqual(max(body_sounds.levelled([1000] + [1, -1] * 2000)), 32767)
        self.assertEqual(body_sounds.levelled([0, 0]), [0, 0])

    def test_the_tables_fit_together(self):
        numbers = [number for number, _, _ in body_sounds.EVENTS]
        self.assertEqual(len(numbers), len(set(numbers)))
        wanted = {action for _, action, _ in body_sounds.EVENTS if action} - {"land"}
        for character, actions in arena_sound.ACTIONS.items():
            missing = {arena_body.RAZORWIFE: {"fly", "fly_end"}, arena_body.TEENSIES: {"fly_end"}, arena_body.TILY: {"fly_end"}}.get(character, set())
            self.assertEqual(set(actions), wanted - missing)
        self.assertEqual(set(arena_sound.ACTIONS), set(arena_sound.BANKS))
        self.assertTrue(all(0 <= loud <= body_sounds.LOUDEST for _, _, loud in body_sounds.EVENTS))

    def test_the_lists_of_a_level_are_found_by_their_move(self):
        level = types.SimpleNamespace(data=bytearray(96), pointers={4: 32, 32: 60, 44: 64, 80: 32})
        level.word = lambda place: struct.unpack_from(">I", level.data, place)[0]
        level.half = lambda place: struct.unpack_from(">H", level.data, place)[0]
        struct.pack_into(">HBBIIHBB", level.data, 0, 20, 30, 5, 0, 0, 77, 2, 0)
        struct.pack_into(">I4H", level.data, 32, 0, 1, 4, 0, 0)
        struct.pack_into(">I4H", level.data, 44, 0, 2, 11, 0, 0)
        struct.pack_into(">2I", level.data, 60, 900, 901)
        self.assertEqual(body_sounds.move_events(level, (20, 5, 77, 2), ">"), {((4, 900), (11, 901))})
        self.assertEqual(body_sounds.move_events(level, (20, 5, 78, 2), ">"), set())

    def test_a_step_is_heard_at_its_frame(self):
        row = list(range(20))
        self.assertEqual([body_sounds.heard_at(frame, row, 20) for frame in (0, 4, 19)], [[0], [4], [19]])
        self.assertEqual(body_sounds.heard_at(4, row[::-1], 20), [15])
        # the legs skip frames under a shot: at the first one past it, once
        self.assertEqual(body_sounds.heard_at(5, [2, 4, 6, 8], 20), [2])
        self.assertEqual(body_sounds.heard_at(1, [16, 19, 2, 5], 20), [2])
        self.assertEqual(body_sounds.heard_at(12, [2, 4, 6, 8], 20), [])

    def test_everyone_has_feet(self):
        for table in (arena_sound.FEET, arena_sound.LANDS):
            self.assertEqual(set(table), set(arena_sound.ACTIONS))
        names = "Play_Gb_PasR Play_BotStepL Play_BotRunR Play_TyStrfL Play_HmLand Play_RbWin_FX1 Play_Dk_Respir Play_RbCanne".split()
        self.assertEqual([bool(arena_sound.STEP_NAMES.search(name)) for name in names], [True] * 5 + [False] * 3)

    def test_sections(self):
        self.assertEqual(body_sounds.move_sound_section([(3, 9, body_sounds.FOOT, 45, [7])]), struct.pack("<12I", 1, 3, 9, 1, 45, 1, 7, 0, 0, 0, 0, 0))
        self.assertEqual(body_sounds.sound_section([([1, -2], True)]), struct.pack("<3I2h", 1, 2, 1, 1, -2))
        self.assertEqual(body_sounds.event_section([(7, 100, [2, 3]), (8, 0, [])]), struct.pack("<19I", 2, 7, 100, 2, 2, 3, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 0))


if __name__ == "__main__":
    unittest.main()
