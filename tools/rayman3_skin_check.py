#!/usr/bin/env python3
"""Check tools/rayman3_skin.py on a small game made here, without Rayman 3.

  python3 tools/rayman3_skin_check.py

Exit code 0 when every check holds.
"""
import contextlib
import io
import os
import struct
import sys
import tempfile
import unittest
import unittest.mock

import rayman3_skin
import skin_file
from rayman3_files_check import GREEN, RED, make_game, pieces, sections, told


class Skins(unittest.TestCase):
    def converted(self, folder):
        body, hands = make_game(folder)
        skins = (("a", "A", "rayman", hands, "rayman"), ("b", "B", "rayman", hands, "rayhands_x"))
        with unittest.mock.patch.multiple(rayman3_skin, BODY=body, SKINS=skins), contextlib.redirect_stdout(io.StringIO()), \
             unittest.mock.patch.object(sys, "argv", ["rayman3_skin.py", folder, os.path.join(folder, "user")]), \
             unittest.mock.patch.object(sys, "stdout", io.TextIOWrapper(io.BytesIO())):
            rayman3_skin.main()
        return [sections(os.path.join(folder, "user", "Skins", name + ".r2skin")) for name in "ab"]

    def test_his_parts_his_hands_and_an_open_mouth(self):
        with tempfile.TemporaryDirectory() as folder:
            suit = self.converted(folder)[1]
        # in the order of their names
        foot, hair_left, hair_right, hand, head, head_open, nothing, torso = pieces(suit["PIEC"])
        for piece, first in ((torso, 0), (foot, 3), (hair_left, 9), (hair_right, 12), (hand, 0)):
            self.assertEqual([point[0] for point in piece[0]], [first, first + 1, first + 2])
        # the head's own triangle and the jaw's; only the jaw goes down
        self.assertEqual([point[0] for point in head[0]], [6, 7, 8, 15, 16, 17])
        down = [b[2] - a[2] for a, b in zip(head[0], head_open[0])]
        share = 45535 / 65535
        for moved, by in zip(down, [0.0] * 3 + [share * rayman3_skin.JAW_OPEN[2]] * 3):
            self.assertAlmostEqual(moved, by, places=5)
        self.assertEqual([piece[1] for piece in (torso, head, hand)], [0, 0, 1])
        self.assertTrue(all(abs(v) < 0.002 for point in nothing[0] for v in point))

    def test_what_is_left_out(self):
        with unittest.mock.patch.object(rayman3_skin, "UPPER_TEETH", range(15, 18)), tempfile.TemporaryDirectory() as folder:
            head = pieces(self.converted(folder)[0]["PIEC"])[4]
        self.assertEqual([point[0] for point in head[0]], [6, 7, 8])

    def test_more_triangles_than_the_game_takes(self):
        piece = [(0.0, 0.0, 0.0)] * 3, [(0.0, 0.0, 1.0)] * 3, [(0.0, 0.0)], [(0, 1, 2, 0, 0, 0)]
        texture, parts = (8, 8, [RED] * 64), [(0, "head", "head", 1.0, rayman3_skin.HEAD)]
        skin_file.write_pieces("A", [texture], {"head": (*piece[:3], piece[3] * 768, 0)}, parts)
        with self.assertRaisesRegex(ValueError, "769"):
            skin_file.write_pieces("A", [texture], {"head": (*piece[:3], piece[3] * 769, 0)}, parts)

    def test_textures_once_and_in_the_right_order(self):
        with tempfile.TemporaryDirectory() as folder:
            plain, suit = self.converted(folder)
        self.assertEqual(struct.unpack_from("<3I", plain["TEXT"]), (1, 8, 8))
        self.assertEqual({texture for _, texture in pieces(plain["PIEC"])}, {0})
        self.assertEqual(struct.unpack_from("<3I", suit["TEXT"]), (2, 8, 8))
        self.assertEqual(suit["TEXT"][12:12 + 256], bytes((*RED, 255)) * 64)
        self.assertEqual(suit["TEXT"][12 + 256 + 8:], bytes((*GREEN, 255)) * 64)

    def test_every_part_of_rayman_has_a_piece(self):
        with tempfile.TemporaryDirectory() as folder:
            part = self.converted(folder)[0]["PART"]
        rows = [struct.unpack_from("<IIif", part, 4 + 64 * i) for i in range(*struct.unpack_from("<I", part))]
        self.assertEqual({kind for points_hash, kind, _, _ in rows if points_hash == 0}, set(range(1, 8)))
        self.assertEqual(len(rows), len(rayman3_skin.DEFAULTS) + len(rayman3_skin.POSES))
        self.assertTrue(all(piece >= 0 for _, _, piece, _ in rows))

    def test_the_names_are_ones_the_game_takes(self):
        for file_name, name, *_ in rayman3_skin.SKINS:
            self.assertRegex(name, r"^[A-Z0-9 ]{1,15}$")
            self.assertRegex(file_name, r"^[a-z0-9_]+$")


class Messages(unittest.TestCase):
    """what goes wrong at the player's is told in a sentence"""

    def test_no_folder(self):
        self.assertEqual(told(rayman3_skin), rayman3_skin.__doc__)

    def test_another_folder(self):
        with tempfile.TemporaryDirectory() as folder:
            self.assertIn("is not Rayman 3's folder", told(rayman3_skin, folder))

    def test_half_a_game(self):
        with tempfile.TemporaryDirectory() as folder:
            make_game(folder)
            os.remove(os.path.join(folder, "Gamedatabin", "Tex32_2.cnt"))
            self.assertIn("tex32_2.cnt is not there", told(rayman3_skin, folder))

    def test_another_rayman(self):
        with tempfile.TemporaryDirectory() as folder:
            make_game(folder)
            self.assertIn("is this Rayman 3 for the PC", told(rayman3_skin, folder, os.path.join(folder, "user")))
            self.assertFalse(os.path.exists(os.path.join(folder, "user")))

    def test_files_that_are_cut_off(self):
        with tempfile.TemporaryDirectory() as folder:
            make_game(folder)
            with open(os.path.join(folder, "Gamedatabin", "fix.PTR"), "r+b") as file:
                file.truncate(6)
            self.assertIn("the game's files are not as expected", told(rayman3_skin, folder, os.path.join(folder, "user")))


if __name__ == "__main__":
    unittest.main()
