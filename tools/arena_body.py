"""The body of a Rayman Arena character: one mesh, its bones and its own moves (for tools/arena_skin.py).

A character's moves are in FISHbin/Anim (races) and TRIBEbin/Anim (battles): aniN.lvl holds tables of
everything but the keys, which are in keyNkf.lvl. A move is a list of channels, each with a position, a
rotation and a scale between two keys, hung under each other anew in every frame. A bone follows a channel.
The menu's model has the bones of the smaller ones the levels use, so every move fits it.
"""
import struct

import arena_borrow
import body_bones
import body_moves
from body_limbs import Limb, two
from body_moves import LOOPS, STANDS, SHOT_PARTS, Move, Tables, held_at, on_the_ground, pace, shot_frames, states_in, with_rests
from skin_file import in_folder

RACE, BATTLE = "FISH", "TRIBE"
SMALL_WEIGHT = 0.004


class Moves(Tables):
    """One character's moves of one set."""
    TABLES, POINTERS = 8, 0x10C
    ORDER = ">"

    def __init__(self, disc, mode, character):
        folder = mode + "bin/Anim/"
        with open(in_folder(disc, folder + "ani%d.lvl" % character), "rb") as file:
            data = file.read()
        with open(in_folder(disc, folder + "key%dkf.lvl" % character), "rb") as file:
            keys = file.read()
        counts = [struct.unpack_from(">4I", data, self.TABLES + 20 * i)[1] for i in range(9)]
        places = [place + 4 for place in struct.unpack_from(">9I", data, self.POINTERS)]
        # the links from bones to channels follow the last table
        super().__init__(data, places, keys, 8, places[self.KEY_OF_FRAME] + self.SIZES[self.KEY_OF_FRAME] * counts[self.KEY_OF_FRAME])


def read_body(level, place):
    """points, normals, uvs, triangles (3 points, 3 uvs), per point [(bone, weight)], bones (start, axes)"""
    count = level.half(place + 20)
    points = [level.floats(level.pointers[place - 12] + 12 * i, 3) for i in range(count)]
    normals = [level.floats(level.pointers[place - 8] + 12 * i, 3) for i in range(count)]
    elements = level.pointers[place + 4]
    mesh, skin = level.pointers[elements], level.pointers[elements + 4]
    faces, face_uvs, used = (level.pointers[mesh + k] for k in (12, 16, 36))
    uvs = [level.floats(level.pointers[mesh + 24] + 8 * i, 2) for i in range(level.half(mesh + 6))]
    triangles = [tuple(level.half(used + 2 * i) for i in level.halves(faces + 6 * k, 3)) + level.halves(face_uvs + 6 * k, 3)
                 for k in range(level.half(mesh + 4))]
    weights = [[] for _ in points]
    for i in range(level.half(skin + 8)):
        entry = level.pointers[skin] + 8 * i
        influences = level.pointers[entry]
        weights[level.half(entry + 4)] = [(level.data[influences + 4 * k + 2], level.half(influences + 4 * k) / 65535)
                                          for k in range(level.data[entry + 6])]
    for own in weights:
        rest = 1 - sum(weight for _, weight in own)
        # what no bone holds follows the mesh itself
        if rest > SMALL_WEIGHT:
            own.append((0, rest))
    bones = []
    for i in range(level.data[skin + 10]):
        bone = level.pointers[skin + 4] + 56 * i
        bones.append((level.floats(bone, 3), tuple(level.floats(bone + 12 + 12 * k, 3) for k in range(3))))
    return points, normals, uvs, triangles, weights, bones


# The races' moves have the same number for every character in the level's table; this is which of the
# character's own moves each one is, in the order of RACE_MOVES
RACE_MOVES = (0x4E, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F, 0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x6D, 0x6E)
GLOBOX, HENCHMAN_800, HENCHMAN_1000, RAZORBEARD, _, RAZORWIFE, TEENSIES, TILY, DARK_GLOBOX = range(9)
RACE_NUMBERS = {
    GLOBOX: (9, 0, 4, 5, 6, 7, 8, 10, 11, 13, 16, 18, 20, 21, 3, 1, 22, 25, 26, 23, 24, 15, 12),
    HENCHMAN_800: (27, 0, 2, 3, 1, 5, 26, 4, 6, 9, 12, 14, 13, 16, 17, 20, 18, 19, 22, 21, 23, 25, 24),
    HENCHMAN_1000: (5, 0, 2, 4, 6, 3, 1, 9, 7, 12, 13, 16, 20, 22, 25, 23, 8, 21, 24, 17, 18, 11, 10),
    RAZORBEARD: (26, 0, 1, 2, 9, 10, 12, 8, 11, 22, 3, 18, 7, 6, 15, 13, 14, 16, 17, 23, 24, 25, 27),
    RAZORWIFE: (18, 0, 1, 3, 4, 5, 7, 9, 8, 10, 13, 15, 17, 19, 6, 20, 2, 11, 24, 21, 22, 25, 23),
    TEENSIES: (1, 0, 5, 4, 10, 13, 11, 12, 14, 2, 8, 6, 15, 17, 16, 19, 20, 18, 23, 22, 21, 25, 24),
    TILY: (24, 0, 2, 1, 5, 7, 27, 9, 11, 6, 14, 10, 15, 17, 18, 19, 20, 16, 23, 21, 22, 25, 26),
}

# Dark Globox is in the battles only: which of those moves stand for the races' (the nearest ones of the
# other characters, who have both). Arena has no others for him: they are Globox's, on his bones (tools/arena_borrow.py)
BATTLES_ONLY = {"idle": 24, "climb_hold": 4, "climb_up": 1, "climb_down": 3, "climb_left": 2, "climb_right": 0, "ledge": 4, "hit": 28}
LENDERS = {DARK_GLOBOX: GLOBOX}

# Arena's shot moves the upper body only, over whatever the legs do: its number in the battles, and the frame
# where the shot leaves the hand, the cannon or the mouth
SHOTS = {GLOBOX: (44, 6), HENCHMAN_800: (44, 3), HENCHMAN_1000: (44, 3), RAZORBEARD: (45, 4), RAZORWIFE: (44, 4), TEENSIES: (42, 2), TILY: (44, 4),
         DARK_GLOBOX: (45, 4)}
# The bone of the hand that holds on in the swings, and where Rayman's is in all of his: the line of the lum ends there
GRIPS = {GLOBOX: 8, HENCHMAN_800: 11, HENCHMAN_1000: 15, RAZORBEARD: 6, RAZORWIFE: 6, TEENSIES: 19, TILY: 8, DARK_GLOBOX: 6}
LEDGE_GRIPS = {DARK_GLOBOX: 7}      # who hangs by his other hand
RAYMAN_GRIP = -0.20, -0.59, 1.86
# The arms and legs, by their bones; of the Teensies also the arms of who sits on the shoulders
RAZORS = two(((10, 9, 12), (11,)), ((2, 1, 6), (4,))) + (Limb((14,), foot=True, hangs=False), Limb((3, 5, 8), (7,), foot=True, low=True))
HENCHMENS_LEGS = two(((12, 8, 9, 13),), ((5, 2, 3, 6),), foot=True)
LIMBS = {
    GLOBOX: two(((4, 1, 8), (6,)), ((5, 2, 9), (7,))) + two(((14, 12),), ((15, 13),), foot=True, hangs=False),
    HENCHMAN_800: two(((7, 10), (11,)), ((1, 4),)) + HENCHMENS_LEGS,
    HENCHMAN_1000: two(((7, 10), (11, 15)), ((1, 4),)) + HENCHMENS_LEGS,
    RAZORBEARD: RAZORS, RAZORWIFE: RAZORS,
    TEENSIES: two(((4, 1, 6),), ((5, 2, 7),)) + two(((10, 8),), ((11, 9),), foot=True, hangs=False) + two(((17, 15, 19),), ((18, 16, 20),)),
    TILY: two(((3, 14, 8),), ((4, 15, 9),)) + two(((6, 10, 16), (12,)), ((7, 11, 17), (13,)), foot=True),
    DARK_GLOBOX: two(((4, 1, 10), (6,)), ((5, 2, 11), (7,))) + two(((8, 18, 16),), ((9, 19, 17),), foot=True),
}
RAZORS_TRUNK = body_bones.Trunk(0, 13, 15, {17: 0, 18: 0, 16: 18, 13: 16, 19: 13, 20: 13, 15: 13})
# and what their arms and legs hang on, for the moves in which the game has them do as Rayman does
TRUNKS = {
    GLOBOX: body_bones.Trunk(17, 16, 3, {0: 17, 16: 17, 3: 16, 10: 3, 11: 3}, (10, 11)),
    HENCHMAN_800: body_bones.Trunk(0, 14, 15, {18: 0, 14: 18, 16: 14, 17: 14, 15: 16}),
    HENCHMAN_1000: body_bones.Trunk(0, 14, 17, {20: 0, 14: 20, 18: 14, 19: 14, 17: 18, 16: 17}),
    RAZORBEARD: RAZORS_TRUNK, RAZORWIFE: RAZORS_TRUNK,
    # the lower one keeps hold of the shoes of the one on its shoulders
    TEENSIES: body_bones.Trunk(0, 27, 26, {25: 0, 14: 25, 3: 14, 12: 3, 13: 14, 27: 0, 26: 27, 28: 26, 21: 0, 22: 0, 23: 0, 24: 0,
                                            4: 14, 1: 4, 6: 1, 5: 14, 2: 5, 7: 2}, still=(4, 5)),
    TILY: body_bones.Trunk(0, 19, 18, {20: 0, 19: 20, 5: 19, 18: 5, 1: 19, 2: 19}, (1, 2)),
    DARK_GLOBOX: body_bones.Trunk(22, 20, 3, {0: 23, 23: 22, 20: 22, 21: 22, 3: 20, 12: 3, 13: 3, 14: 3, 15: 3}, (12, 13, 14, 15)),
}
# Where the palms of an open hand look to in the mesh as it was made, by the last bone of the arm
GLOBOX_PALM, RAZORS_PALM = (0.0, -0.1, -1.0), (0.0, -0.93, -0.36)
PALMS = {GLOBOX: {8: GLOBOX_PALM, 9: GLOBOX_PALM}, DARK_GLOBOX: {10: GLOBOX_PALM, 11: GLOBOX_PALM},
         RAZORBEARD: {12: RAZORS_PALM, 6: RAZORS_PALM}, RAZORWIFE: {12: RAZORS_PALM, 6: RAZORS_PALM}, TILY: {8: (1.0, 0.0, 0.0), 9: (-1.0, 0.0, 0.0)}}
# what is under a shot
SHOT_BASES = "idle", "run", "strafe", "strafe_left", "strafe_right", "back", "fall", "fly", "ledge"

GOING = "walk", "run", "strafe", "strafe_left", "strafe_right", "back"
# What a move is for: name, set, its number there, flags. The battles' numbers are the same for all.
MOVES = (
    ("idle", RACE, 0x52, LOOPS | STANDS), ("wait", RACE, 0x6D, STANDS), ("walk", RACE, 0x53, LOOPS | STANDS), ("run", RACE, 0x54, LOOPS | STANDS),
    ("jump", BATTLE, 12, 0), ("fall", BATTLE, 9, LOOPS), ("land", BATTLE, 20, STANDS), ("somersault", BATTLE, 17, 0),
    ("fly_start", BATTLE, 10, 0), ("fly", BATTLE, 11, LOOPS), ("fly_end", BATTLE, 16, 0),
    ("climb_hold", RACE, 0x55, LOOPS), ("climb_up", RACE, 0x56, LOOPS), ("climb_down", RACE, 0x57, LOOPS),
    ("climb_left", RACE, 0x58, LOOPS), ("climb_right", RACE, 0x59, LOOPS), ("ledge", RACE, 0x5D, LOOPS), ("pull_up", RACE, 0x5E, 0),
    ("strafe", RACE, 0x5F, LOOPS | STANDS), ("strafe_left", RACE, 0x60, LOOPS | STANDS), ("strafe_right", RACE, 0x61, LOOPS | STANDS), ("back", RACE, 0x62, LOOPS | STANDS),
    ("slide", RACE, 0x63, LOOPS), ("slide_left", RACE, 0x64, LOOPS), ("slide_right", RACE, 0x65, LOOPS), ("hit", RACE, 0x4E, 0),
    ("swing_front", BATTLE, 5, LOOPS), ("swing_back", BATTLE, 6, LOOPS), ("swing_to_front", BATTLE, 7, 0), ("swing_to_back", BATTLE, 8, 0),
    ("squash_start", BATTLE, 27, 0), ("squash", BATTLE, 13, LOOPS), ("squash_end", BATTLE, 26, 0), ("trick", BATTLE, 14, 0),
)

# What Rayman does in each of the 312 states of Rayman 2, as a move of the above and how much higher it is
# to be. Riding has none of its own in Arena: the nearest one stands for it. Nor have the climb between two walls,
# carrying a keg, going under a net and swimming: in those the game has a body do as Rayman does (tools/body_bones.py)
CEILING = 0.55      # Rayman's hands under a net against Arena's on a ledge
STATES = (
    ("idle", 0, "0 5 13 31 64 70-71 77-79 118 128-129 145 170 180-182 184-185 187"),
    ("wait", 0, "153 295-311"),
    ("walk", 0, "1 12 140 177 179 284"),
    ("run", 0, "2 81 85 93-94 178 285-286"),
    ("jump", 0, "4 89 112 126 183 186 263"),
    ("fall", 0, "6-8 17-19 46-47 86-87 91-92 108 110-111 113 141-142 148-150 163-166 262"),
    ("land", 0, "3 9 97 139 147 294"),
    ("somersault", 0, "88 90 109 144 282-283"),
    ("fly_start", 0, "22 25"), ("fly", 0, "23 26"), ("fly_end", 0, "24 27"),
    ("climb_hold", 0, "32 37-40 42 45"), ("climb_up", 0, "33 41"), ("climb_down", 0, "34"), ("climb_right", 0, "35 44"), ("climb_left", 0, "36 43"),
    ("ledge", 0, "20-21"), ("ledge", CEILING, "11 14-16 28-29 134-137"), ("pull_up", 0, "30"),
    # round a target
    ("strafe", 0, "61 63 281"), ("strafe_left", 0, "58-59 279"), ("strafe_right", 0, "60 65 280"), ("back", 0, "62 66 278"),
    # shots: charging or about to throw, and the two hands' throws
    ("aim_idle", 0, "190-191 253-254"), ("throw_idle", 0, "193 252"), ("follow_idle", 0, "194"), ("throw_again_idle", 0, "192 255"), ("follow_again_idle", 0, "189"),
    ("aim_run", 0, "257 259"), ("throw_run", 0, "251 256"), ("follow_run", 0, "250"), ("throw_again_run", 0, "248 258"), ("follow_again_run", 0, "249"),
    ("aim_strafe", 0, "233-234"), ("throw_strafe", 0, "216 232"), ("follow_strafe", 0, "217"),
    ("throw_again_strafe", 0, "220 235"), ("follow_again_strafe", 0, "223"),
    ("aim_strafe_left", 0, "241 247"), ("throw_strafe_left", 0, "218 236"), ("follow_strafe_left", 0, "227"),
    ("throw_again_strafe_left", 0, "231 242"), ("follow_again_strafe_left", 0, "228"),
    ("aim_strafe_right", 0, "237 245"), ("throw_strafe_right", 0, "222 244"), ("follow_strafe_right", 0, "224"),
    ("throw_again_strafe_right", 0, "229 239"), ("follow_again_strafe_right", 0, "219"),
    ("aim_back", 0, "238 243"), ("throw_back", 0, "226"), ("follow_back", 0, "225"), ("throw_again_back", 0, "230 240 246"), ("follow_again_back", 0, "221"),
    # in the air
    ("aim_fall", 0, "268 271"), ("throw_fall", 0, "213 267"), ("follow_fall", 0, "214"), ("throw_again_fall", 0, "212 270"), ("follow_again_fall", 0, "215"),
    ("aim_fly", 0, "201 204"), ("throw_fly", 0, "272-273 275"), ("follow_fly", 0, "274 277"), ("throw_again_fly", 0, "203 276"), ("follow_again_fly", 0, "202"),
    ("aim_ledge", CEILING, "195-196 264 269"), ("throw_ledge", CEILING, "197 265"), ("follow_ledge", CEILING, "198"),
    ("throw_again_ledge", CEILING, "199 266"), ("follow_again_ledge", CEILING, "200"),
    ("slide", 0, "95-96 167 175-176 260-261 287-289"), ("slide_left", 0, "171 173"), ("slide_right", 0, "172 174"),
    # on water skis and seated
    ("slide", 0, "155-160"),
    ("hit", 0, "161-162"), ("trick", 0, "138"),
    ("swing_to_front", 0, "72"), ("swing_back", 0, "73"), ("swing_to_back", 0, "74"), ("swing_front", 0, "75"),
    ("squash_start", 0, "169"), ("squash", 0, "168"), ("squash_end", 0, "146"),
    # body_bones.FOLLOWED, where the game poses it after Rayman: this is for a game without his animations
    ("idle", 0, "99 101 103-105 107 114-115 151-152"), ("walk", 0, "100"), ("climb_hold", 0, "10 119-125 127 130-133"),
    ("fly", 0, "48-57 67-69 76 80 82-84 98 102 106 116-117 143 154 188 205-211 290-293"),
)


def move_names():
    """in the order of the file"""
    return [move[0] for move in MOVES] + [part + "_" + base for base in SHOT_BASES for part in ("aim",) + SHOT_PARTS]


def state_table():
    return body_moves.state_table(STATES, move_names())


class Body:
    """A character ready to be written: the model, the moves above, each (name, flags, poses, speed over the ground)."""

    def __init__(self, disc, level, place, character, lenders_place=None):
        self.model = read_body(level, place)
        self.trunk, self.limbs = TRUNKS[character], LIMBS[character]
        races = character in RACE_NUMBERS
        sets = {mode: Moves(disc, mode, character) for mode in ((RACE, BATTLE) if races else (BATTLE,))}
        lender = LENDERS.get(character)
        numbers = dict(zip(RACE_MOVES, RACE_NUMBERS[character if races else lender]))
        if lender is not None:
            lenders_model = read_body(level, lenders_place)
            sets[RACE] = Moves(disc, RACE, lender)
        self.moves, bases = [], {}
        # of each move: the set and number of the one on the disc whose feet it shows, what tells that one, and its frames; None: made here
        self.sources = []
        for name, mode, number, flags in MOVES:
            lent = mode == RACE and not races and name not in BATTLES_ONLY
            if mode == RACE:
                mode, number = (RACE, numbers[number]) if races or lent else (BATTLE, BATTLES_ONLY[name])
            move = Move(sets[mode], number)
            order = range(move.frames)
            poses = move.poses((lenders_model if lent else self.model)[5], order)
            if lent and poses is not None:
                lenders_poses, poses = poses, arena_borrow.carried_over(self.model[5], lenders_model[5], poses)
                if name == "pull_up":
                    poses = arena_borrow.with_hands_of(self.model, poses, lenders_model, lenders_poses)
            if poses is None:
                raise ValueError("move %s is not one of the body" % name)
            standing = poses if flags & LOOPS else poses[-1:]
            speed = pace(self.model, poses) if name in GOING else 0.0
            bases[name] = move, order, flags, standing, speed, lent
            if flags & STANDS or (lent and name.startswith("slide")):
                poses = on_the_ground(self.model, poses, standing)
            if name.startswith("swing_"):
                poses = held_at(self.model, poses, GRIPS[character], RAYMAN_GRIP)
            self.moves.append((name, flags, poses, speed))
            self.sources.append((mode, number, move.told_by(number), list(order)))
        self.moves = with_rests(self.moves)
        names = [move[0] for move in MOVES]
        number, leaves = SHOTS[character]
        shot = Move(sets[BATTLE], number)
        for name in SHOT_BASES:
            move, order, flags, standing, speed, lent = bases[name]
            for part, under, over in shot_frames(len(order), shot.frames, leaves):
                frames = [order[frame] for frame in under]
                hand = LEDGE_GRIPS.get(character, GRIPS[character]) if name == "ledge" else None
                if lent:
                    under, calm = move.poses(lenders_model[5], frames), bases["idle"][0]
                    own = calm.poses(self.model[5], [0] * len(frames), (shot, over))
                    poses = arena_borrow.carried_over(self.model[5], lenders_model[5], under, own)
                else:
                    poses = move.poses(self.model[5], frames, (shot, over), hand)
                if flags & STANDS:
                    poses = on_the_ground(self.model, poses, standing)
                aims = part == "aim"
                self.moves.append((part + "_" + name, LOOPS if aims else 0, poses, speed if aims else 0.0))
                self.sources.append(self.sources[names.index(name)][:3] + (frames,))
        if [move[0] for move in self.moves] != move_names():
            raise ValueError("the moves are not in the order of the states' table")
        if character in PALMS:
            self.moves.append(hold_of(self.model, self.moves[0], self.limbs, PALMS[character]))
            self.sources.append(self.sources[0])


def hold_of(model, idle, limbs, palms):
    """the move to follow Rayman from, which no state has: as it stands, with its hands turned for what they hold"""
    _, flags, poses, speed = idle
    return "hold", flags, [body_bones.with_palms_in(model, pose, limbs, palms) for pose in poses], speed


def follow_sections(body):
    names = [move[0] for move in body.moves]
    rest = names.index("hold" if "hold" in names else "idle")
    return ((b"BONE", body_bones.bone_section(body.model, body.moves[rest][2][0], rest, body.trunk, body.limbs)),
            (b"FOLW", body_bones.follow_section(sorted(states_in(body_bones.FOLLOWED)))))
