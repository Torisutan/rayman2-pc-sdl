#!/usr/bin/env python3
"""Check tools/rayman3_character.py on small shapes and a small game made here, without Rayman 3.

  python3 tools/rayman3_character_check.py

Exit code 0 when every check holds.
"""
import os
import struct
import tempfile
import unittest
import unittest.mock

import body_bones
import body_limbs
import body_matrix
import body_moves
import body_sounds
import rayman3_character
import rayman3_hoodlum
import rayman3_sound
from rayman3_files_check import GREEN, RED, make_game, told


class StillMove:
    """a move in which he stands as he was made"""
    frames = 150

    def __init__(self, moves, number):
        self.number = number


def mesh(bones, height, points=((0.0, 0.0, 0.0), (0.1, 0.0, 0.0), (0.0, 0.1, 0.0))):
    """a triangle for the mesh itself and one for each bone"""
    aside = [0.0] + [0.3 if bone % 2 else -0.3 for bone in range(1, bones + 1)]     # his left is odd
    places = [(x + aside[bone], y, z + height + 0.1 * bone) for bone in range(bones + 1) for x, y, z in points]
    weights = [[(bone, 1.0)] for bone in range(bones + 1) for _ in points]
    triangles = [(3 * i, 3 * i + 1, 3 * i + 2, 0, 0, 0) for i in range(bones + 1)]
    return (places, [(0.0, 0.0, 1.0)] * len(places), [(0.0, 0.0)], triangles, weights,
            [((-aside[bone], 0.0, -height - 0.1 * bone), UNTURNED) for bone in range(1, bones + 1)])


UNTURNED = (1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0)
# a gun that points ahead: its end is where its points are highest as it was made
AHEAD = (1.0, 0.0, 0.0, -0.3), (0.0, 0.0, -1.0, 0.0), (0.0, 1.0, 0.0, 1.0)


class Hoodlum(unittest.TestCase):
    def body(self, gun=None):
        def pose(mover, number, frame, strike=None, holds=False):
            stands = tuple(row + (0.0,) for row in UNTURNED)
            return [stands] * rayman3_hoodlum.ON_BACK + [AHEAD, stands]

        gun = gun or mesh(0, 0.0, ((0.0, 0.0, 0.0), (0.0, 0.0, 2.0), (0.0, 0.1, 0.0)))
        with unittest.mock.patch.object(rayman3_hoodlum, "Move", StillMove), unittest.mock.patch.object(rayman3_hoodlum.Mover, "pose", pose):
            return rayman3_hoodlum.Body(None, mesh(rayman3_hoodlum.BONES, 0.5), gun, mesh(0, 2.0))

    def test_every_state_has_one_move(self):
        states = [state for _, _, text in rayman3_hoodlum.STATES + (("idle", 0, rayman3_hoodlum.FOLLOWED),) for state in body_moves.states_in(text)]
        self.assertEqual(sorted(states), list(range(body_moves.RAYMAN_STATES)))
        self.assertEqual({name for name, _, _ in rayman3_hoodlum.STATES} | {"carry"}, set(rayman3_hoodlum.move_names()))
        self.assertEqual(len(rayman3_hoodlum.state_table()), body_moves.RAYMAN_STATES)

    def test_he_follows_at_least_where_the_others_do(self):
        self.assertLessEqual(set(body_moves.states_in(body_bones.FOLLOWED)), set(body_moves.states_in(rayman3_hoodlum.FOLLOWED)))

    def test_his_balloon_is_out_only_where_rayman_uses_his_helicopter(self):
        flies = {state for name, _, text in rayman3_hoodlum.STATES if "fly" in name for state in body_moves.states_in(text)}
        self.assertEqual(flies, {*range(22, 28), *range(201, 205), *range(272, 278)})

    def test_his_palms_look_at_each_other_when_he_does_as_rayman_does(self):
        body = self.body()
        pose = dict(zip([move[0] for move in body.moves], [move[2] for move in body.moves]))["carry"][0]
        for bone, palm in rayman3_hoodlum.PALMS.items():
            limb = next(limb for limb in rayman3_hoodlum.LIMBS if limb.bones[-1] == bone)
            places = body_limbs.places_of(pose, limb.bones, body_limbs.rest_of(body.model))
            looks = body_matrix.moved(body_matrix.split(pose[bone])[0], palm)
            self.assertLess(looks[0] * places[bone][0], 0.0)

    def test_his_moves_and_where_each_frame_comes_from(self):
        body = self.body()
        self.assertEqual([move[0] for move in body.moves], rayman3_hoodlum.move_names())
        self.assertEqual([len(move[2]) for move in body.moves], [len(source) for source in body.sources])
        self.assertEqual(len(body.model[5]), rayman3_hoodlum.BONES + 2)
        speeds = {name: speed for name, _, _, speed in body.moves if speed}
        self.assertEqual(speeds, {name: rayman3_hoodlum.SPEEDS[name.replace("aim_", "")] for name in ("walk", "run", "aim_run", "aim_strafe", "aim_back")})

    def test_the_muzzle_is_on_the_balls_way_as_it_leaves(self):
        body = self.body()
        moves = {move[0]: move[2] for move in body.moves}
        for base, number, height in rayman3_hoodlum.SHOT_BASES:
            for side, aside in rayman3_hoodlum.sides_of(base):
                x, y, z = rayman3_hoodlum.muzzle(body.model, moves["throw_%s_%s" % (base, side)][rayman3_hoodlum.BALL_LEAVES])
                self.assertAlmostEqual(x, aside, places=2)
                self.assertLess(y, 0)
                if number != rayman3_hoodlum.AIMS:
                    self.assertAlmostEqual(z, height, places=2)

    def test_he_hangs_where_rayman_does(self):
        body = self.body()
        for name, _, poses, _ in body.moves:
            if "_hang" in name:
                for pose in poses:
                    for at, wanted in zip(rayman3_hoodlum.middle_of(body.model, pose, rayman3_hoodlum.LEFT_FIST), rayman3_hoodlum.HOLD):
                        self.assertAlmostEqual(at, wanted, places=5)
                    self.assertEqual(pose[rayman3_hoodlum.AIR_BAG][0][0], 0.0)

    def test_a_strike_is_laid_over_the_hem(self):
        hem, hand, trunk = rayman3_hoodlum.HEM_CHANNELS[0], rayman3_hoodlum.LEFT_ARM_CHANNELS[0], rayman3_hoodlum.BODY_CHANNEL
        under, over = ({channel: (kind + " turn", kind + " place") for channel in (hem, hand, trunk, 99)} for kind in ("under", "over"))
        local, parents = rayman3_hoodlum.struck(under, {99: 1}, over, {99: 2, hem: 2}, False)
        self.assertEqual(local, {hem: under[hem], hand: over[hand], 99: over[99], trunk: ("over turn", "under place")})
        self.assertEqual(parents, {99: 2})
        local, _ = rayman3_hoodlum.struck(under, {}, over, {}, True)
        self.assertEqual((local[hand], local[trunk]), (under[hand], under[trunk]))

    def test_a_gun_of_any_length_hangs_by_its_middle(self):
        for near, far in ((0.0, 2.0), (-1.0, 0.6)):
            body = self.body(gun=mesh(0, 0.0, ((0.0, 0.0, near), (0.0, 0.0, far), (0.0, 0.1, near))))
            turn, place = body_matrix.split({move[0]: move[2] for move in body.moves}["carry"][0][rayman3_hoodlum.ON_BACK])
            middle = body_matrix.plus(body_matrix.moved(turn, (0.0, 0.0, (near + far) / 2)), place)
            self.assertAlmostEqual(middle[2], rayman3_hoodlum.SIZE * rayman3_hoodlum.BACK_HEIGHT, places=5)

    def test_other_meshes_than_his(self):
        with self.assertRaisesRegex(ValueError, "bones they should have"):
            self.body(gun=mesh(1, 0.0))

    def test_the_file_has_its_sections(self):
        file = rayman3_character.write_character("X", ["Y", "Z"], [(2, 2, [RED] * 4)] * 2, self.body(), ([([1, -1], False)], [], []))
        found = {file[place:place + 4] for place in range(16, len(file), 4)}
        looks = file.index(b"LOOK") + 8
        self.assertEqual((file[looks], file[looks + 4:looks + 5], file[looks + 24:looks + 25]), (2, b"Y", b"Z"))
        self.assertLessEqual({b"TEXT", b"LOOK", b"BODY", b"MOVE", b"STAT", b"SNDS", b"SEVT", b"MSND", b"BONE", b"FOLW"}, found)


class Sheet(unittest.TestCase):
    def test_each_texture_at_its_place_with_its_edge_around_it(self):
        own = [(wide, high, [color] * (wide * high)) for (_, _, wide, high), color in zip(rayman3_character.PLACES, (RED, GREEN, RED))]
        width, height, texels = rayman3_character.on_sheet(own)
        self.assertEqual((width, height, len(texels)), (*rayman3_character.SHEET, width * height))
        for (left, top, wide, high), color in zip(rayman3_character.PLACES, (RED, GREEN, RED)):
            self.assertEqual([texels[y * width + x] for x, y in ((left - 16, top - 16), (left + wide + 15, top + high + 15))], [color] * 2)
        with self.assertRaisesRegex(ValueError, "another size"):
            rayman3_character.on_sheet([(8, 8, [RED] * 64)])

    def test_the_places_do_not_touch(self):
        taken, edge = set(), rayman3_character.EDGE
        for left, top, wide, high in rayman3_character.PLACES:
            own = {(x, y) for x in range(left - edge, left + wide + edge) for y in range(top - edge, top + high + edge)}
            self.assertTrue(all(0 <= x < rayman3_character.SHEET[0] and 0 <= y < rayman3_character.SHEET[1] for x, y in own))
            self.assertFalse(own & taken)
            taken |= own

    def test_uvs_follow_their_texture(self):
        own = lambda uv: ([], [], [uv], [], [], [])
        left, top, wide, high = place = rayman3_character.PLACES[1]
        self.assertEqual(rayman3_character.with_uvs_on_sheet(own((0.5, 0.25)), place)[2], [((left + wide / 2) / 1024, (top + high / 4) / 512)])
        with self.assertRaisesRegex(ValueError, "goes round"):
            rayman3_character.with_uvs_on_sheet(own((1.5, 0.25)), place)


def voice_file(rows, last, codes, bits=4, count=None):
    """Ubisoft's ADPCM: each row of codes a multiple of 8 long; each frame begins anew, with a step of 1000"""
    data, size = b"", max(map(len, rows))
    for i, row in enumerate(rows):
        if i % 2 == 0:
            data += struct.pack("<4i18h", 2, 1000, *(0,) * 20)
        for at in range(0, len(row), 8):
            data += struct.pack("<I", int("".join("%x" % code for code in row[at:at + 8]), 16))
        data += b"\0"
    total = sum(map(len, rows)) if count is None else count
    return struct.pack("<12I", 8, total, len(rows), last, codes or size, 2, 0, 0, 0, bits, 0, 1) + data


def resource(kind, number, data, links=(), versions=()):
    return kind, number, data, links, versions


def bank_file(resources):
    data, index = bytearray(4), b"INDX" + struct.pack("<2I", 2, len(resources))
    for kind, number, body, links, versions in resources:
        index += struct.pack("<I", len(kind)) + kind.encode() + struct.pack("<6I", *number, len(data), len(body), 0, len(links))
        index += b"".join(struct.pack("<2I", *link) for link in links) + struct.pack("<I", len(versions))
        index += b"".join(language + struct.pack("<3I", 1, *own) for language, own in versions)
        data += body
    data[:4] = struct.pack("<I", len(data))
    return bytes(data) + index


def wave_entry(name, kind, length, first):
    riff = b"RIFF" + bytes(4) + b"WAVEfmt " + struct.pack("<I2H2I2H", 16, kind, 1, 11025, 0, 0, 0) + b"datx" + struct.pack("<3I", 8, length, first)
    return b"head" + name + riff


def event(name):
    return struct.pack("<I", 8) + bytes(20) + struct.pack("<I", len(name) + 1) + name.encode() + b"\0"


class Sounds(unittest.TestCase):
    def test_a_voice_is_decoded(self):
        """
        Code 7 is no change, 8 up and 6 down. With the step at 1000, 954 and 925 a change is 2 to the power of
        (step + 8) / 256, which is 13 both times: rounded down, and below zero away from it
        """
        row = [7, 8, 6, 7, 7, 7, 7, 7]
        samples = rayman3_sound.decoded(voice_file([row, row, row], 8, 8))
        self.assertEqual(samples[:3], [0, 13, -13])
        # a frame begins with what stands in it, its second row goes on
        self.assertEqual((len(samples), samples[16:19]), (24, [0, 13, -13]))
        self.assertEqual(rayman3_sound.decoded(voice_file([row], 8, 8, count=3)), [0, 13, -13])

    def test_a_voice_of_another_kind(self):
        row = [7] * 8
        with self.assertRaisesRegex(ValueError, "another kind"):
            rayman3_sound.decoded(voice_file([row], 8, 8, bits=6))
        with self.assertRaisesRegex(ValueError, "cut short"):
            rayman3_sound.decoded(voice_file([row], 8, 8, count=9))
        broken = bytearray(voice_file([row], 8, 8))
        broken[48] = 5
        with self.assertRaisesRegex(ValueError, "frame"):
            rayman3_sound.decoded(bytes(broken))

    def bank(self, folder, changed=()):
        switch = struct.pack("<I", 4) + b"Swit" + struct.pack("<7I", 3, 50, 1, 0, 1, 33, 2) + struct.pack("<6I", 32, 1, 4, 33, 1, 5)
        entries = {
            "event": resource("CEventResData", (1, 1), event("Play_Cry"), [(1, 2)]), "cry": resource("CPCWavResData", (1, 2), b"", (), [(b"  rf", (2, 1)), (b"  ne", (2, 2))]),
            "steps": resource("CEventResData", (1, 6), event("Play_Step"), [(1, 3)]), "switch": resource("CSwitchResData", (1, 3), switch, [(1, 4), (1, 5)]),
            "grass": resource("CPCWavResData", (1, 4), b"", (), [(b"  rf", (2, 1))]), "stone": resource("CPCWavResData", (1, 5), b"", (), [(b"  rf", (2, 3))]),
            "french": resource("CPCWaveFileIdObj", (2, 1), b""), "english": resource("CPCWaveFileIdObj", (2, 2), wave_entry(b"DATA.HOS", 1, 6, 4)),
            "foot": resource("CPCWaveFileIdObj", (2, 3), wave_entry(b"Data.hst", 2, 105, 2))}
        entries.update(changed)
        for name, content in (("WOOD_10.HXC", bank_file(list(entries.values()))), ("Data.HOS", bytes(4) + struct.pack("<3h", 5, -6, 7)), ("DATA.hst", bytes(2) + voice_file([[7, 8, 6] + [7] * 5], 8, 8))):
            with open(os.path.join(folder, name), "wb") as file:
                file.write(content)
        return rayman3_sound.GameBank(folder)

    def test_a_cry_in_english_and_a_step_on_the_usual_ground(self):
        with tempfile.TemporaryDirectory() as folder:
            bank = self.bank(folder)
            events = bank.events()
            self.assertEqual(bank.waves(events["Play_Cry"]), [(2, 2)])
            self.assertEqual(bank.waves(events["Play_Step"]), [(2, 3)])
            self.assertEqual(bank.wave((2, 2)), (11025, [5, -6, 7], False))
            rate, samples, _ = bank.wave((2, 3))
            self.assertEqual((rate, samples[:3]), (11025, [0, 13, -13]))

    def test_a_wave_that_is_not_there(self):
        for entry, told in ((wave_entry(b"OTHER.HO", 1, 6, 4), "not in Data.hos"), (wave_entry(b"DATA.HOS", 1, 60, 4), "Data.hos is cut short")):
            with tempfile.TemporaryDirectory() as folder, self.assertRaisesRegex(ValueError, told):
                self.bank(folder, {"english": resource("CPCWaveFileIdObj", (2, 2), entry)}).wave((2, 2))

    def test_the_frames_of_a_move_by_his_own_moves(self):
        self.assertEqual(rayman3_sound.runs([(3, 0), (3, 1), (5, 4), (3, 2)]), [(3, [0, 1]), (5, [4]), (3, [2])])

    def test_what_he_does_has_a_sound(self):
        self.assertEqual(set(rayman3_sound.ACTIONS), {action for _, action, _ in body_sounds.EVENTS if action} - {"land"})
        self.assertLessEqual(set(rayman3_sound.LOUD), set(rayman3_sound.ACTIONS))
        self.assertEqual([bool(rayman3_sound.STEP_NAMES.search(name)) for name in ("Play_SW_CagGen1R", "Play_SR_CagGen1L", "Play_SL_CagGen1")], [True, True, False])


class Messages(unittest.TestCase):
    """what goes wrong at the player's is told in a sentence"""

    def test_a_game_without_the_hoodlum(self):
        for lost, said in (("World/SOUND/data.HST", "Data.hst is not there"), ("WOOD_10/Wood_10.LVL", "wood_10/wood_10.lvl is not there"), ("Wood_50/wood_50.PTR", "wood_50/wood_50.ptr is not there")):
            with tempfile.TemporaryDirectory() as folder:
                make_game(folder)
                os.remove(os.path.join(folder, "Gamedatabin", lost))
                self.assertIn(said, told(rayman3_character, folder).replace(os.sep, "/"))

    def test_a_hoodlum_who_is_not_as_he_is_known(self):
        with tempfile.TemporaryDirectory() as folder:
            make_game(folder)
            self.assertIn("the game's files are not as expected", told(rayman3_character, folder, os.path.join(folder, "user")))
            self.assertFalse(os.path.exists(os.path.join(folder, "user")))

    def test_his_names_are_ones_the_game_takes(self):
        for file_name, name, *_, looks in rayman3_character.HOODLUMS:
            for shown in (name, *(look for look, _ in looks)):
                self.assertRegex(shown, r"^[A-Z0-9 ]{1,15}$")
            self.assertRegex(file_name, r"^[a-z0-9_]+$")

    def test_all_are_skins_of_one_character(self):
        """the menu puts a name that ends in another's under that one"""
        (_, giver, *_), *others = rayman3_character.HOODLUMS
        self.assertTrue(others)
        for _, name, *_ in others:
            self.assertTrue(name.endswith(" " + giver))
        looks = [look for *_, own in rayman3_character.HOODLUMS for look, _ in own]
        self.assertEqual(len(set(looks)), len(looks))


if __name__ == "__main__":
    unittest.main()
