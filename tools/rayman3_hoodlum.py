"""The Hoodlum with the hat of Rayman 3: one body of his meshes, and his own moves (for tools/rayman3_character.py).

He is a level's own: his meshes and moves are in the files of wood_10, as in those of every level he is in. His gun and the
balloon he floats on are meshes without bones. He wears a robe and has no legs: where the game has him do as Rayman does,
its hem goes where Rayman's feet are, and his gun is on his back.
"""
import math

import body_bones
import body_moves
from body_limbs import Limb, holder, posed
from body_matrix import joined, minus, moved, plus, product, turned
from body_moves import LOOPS, STANDS, Move, held_at, states_in
from rayman3_files import BONE_ELEMENT, TRIANGLE_ELEMENT

LEVEL = "wood_10"
# points and triangles of his meshes, and their textures
BODY, GUN, BALLOON = ((282, 534), "cagsniper_elite"), ((68, 122), "cagsniper_gun"), ((48, 92), "cag_ballon")
SMALL_WEIGHT = 0.004
# He is half as tall again as Rayman in his own game; here he has to go where Rayman goes
SIZE = 0.72

# The channels: what each mesh hangs on, and those of the hem, the head with the hat, and each arm
BODY_CHANNEL, GUN_CHANNEL, BALLOON_CHANNEL = 14, 23, 12
HEM_CHANNELS, LEFT_ARM_CHANNELS = (2, 3), (0, 4, 37, 39)
HIDDEN, NO_ELEMENT = ((0.0, 0.0, 0.0),) * 3, 0xFFFF

# The bones of the one body: the mesh itself, 12 of its own, his gun and his balloon
TRUNK, LEFT_SHOULDER, RIGHT_SHOULDER, LEFT_HEM, RIGHT_HEM, LEFT_FIST, RIGHT_FIST, LEFT_ELBOW, RIGHT_ELBOW, LEFT_WRIST, RIGHT_WRIST, HAT, HEAD, ON_BACK, AIR_BAG = range(15)
BONES = 12
LIMBS = (Limb((LEFT_SHOULDER, LEFT_ELBOW, LEFT_WRIST), (LEFT_FIST,)), Limb((RIGHT_SHOULDER, RIGHT_ELBOW, RIGHT_WRIST), (RIGHT_FIST,)),
         Limb((LEFT_HEM,), foot=True, hangs=False), Limb((RIGHT_HEM,), foot=True, hangs=False))
TRUNKS = body_bones.Trunk(TRUNK, TRUNK, HEAD, {HEAD: TRUNK, HAT: HEAD, ON_BACK: TRUNK, AIR_BAG: TRUNK})
# Where his palms look to in the mesh as it was made, with his hands up before him
PALMS = {LEFT_WRIST: (0.43, -0.9, 0.11), RIGHT_WRIST: (-0.43, -0.9, 0.11)}
# How the gun hangs on his back: aslant, and its middle so high
ASLANT, GUNS_MIDDLE, BACK_HEIGHT, BACK_WIDTH = math.radians(-55), 0.78, 1.45, 0.45

# In the air Rayman's place is at his feet and his torso this high
IN_AIR = 1.0
# What a move is for: name, his own moves one after the other, each with its frames or whole, flags
CRY, THINKS, RESTLESS = ((153, None),), ((146, None), (147, None), (147, None), (148, None)), ((134, None),)
SLEEPS = (158, None), (159, None), (162, None), (163, None), (164, None), (164, None), (166, None)
MOVES = (
    ("idle", ((105, None),), LOOPS | STANDS), ("walk", ((106, None),), LOOPS | STANDS), ("run", ((107, None),), LOOPS | STANDS),
    # from going up to coming down, which is as long as Rayman goes up
    ("jump", ((116, None),), 0), ("fall", ((113, None),), LOOPS), ("land", ((112, None),), STANDS),
    # he lets the balloon out of his hand, it fills and lifts him; then he lets it go
    ("fly_start", ((118, range(26, 48, 3)),), 0), ("fly", ((119, None),), LOOPS), ("fly_end", ((120, range(0, 11)),), 0),
    ("hit", ((109, None),), STANDS), ("hit_in_air", ((109, None),), 0), ("trick", CRY, STANDS),
    ("squash_start", ((115, None),), STANDS), ("squash", ((115, (4, 3, 3, 4)),), LOOPS | STANDS), ("squash_end", ((117, None),), STANDS),
)
RESTS = 4
MUZZLE_RIM, AIM_ROUNDS = 0.05, 8
AIMS, FIRES = 108, 135
# The ball leaves Rayman's hand halfway the first state of a shot, which the game decides. That is beside his gun, so he
# points the muzzle at the ball's way, holds it there as the ball passes, and only then the gun kicks
THROW = (AIMS, 0), (AIMS, 0), (AIMS, 0), (AIMS, 0), (FIRES, 0), (FIRES, 1)
FOLLOW = tuple((FIRES, frame) for frame in (3, 5, 7, 9, 11, 12))
BALL_LEAVES = 3
POINTS = (1 / 3, 2 / 3, 1, 1, 1, 1), (1, 2 / 3, 1 / 3, 0, 0, 0)
# Where the ball is as it leaves, aside and up: Rayman throws with one hand and with the other in turn. At his own run, and in the air
BALL_RIGHT, BALL_LEFT = -0.58, 0.235
# What his hem does under a shot, and how high the ball is: the gun at the ready. By his left hand he hangs as on his balloon
SHOT_BASES = (("idle", AIMS, 1.4), ("run", 107, 1.42), ("strafe", 106, 1.42), ("back", 106, 1.42), ("fall", 113, 1.12), ("fly", 119, 1.0), ("hang", 119, 0.93))
SIDES = ("right", BALL_RIGHT), ("left", BALL_LEFT)
ASIDE = {"fly": {"right": 0.2, "left": -0.24}, "hang": {"right": 0.0}}
# Where Rayman's left hand holds what he hangs on
HOLD = 0.06, 0.03, 2.18
# Over the ground, as nothing of a robe stays where it is: that of Rayman's moves of the same length
SPEEDS = {"walk": 2.4, "run": 6.5, "strafe": 3.6, "back": 3.4}

STATES = (
    ("idle", 0, "0 5 13 31 64 70-71 77-79 118 128-129 145 170 180-182 184-185 187"),
    ("wait", 0, "153 295-311"),
    ("walk", 0, "1 12 140 177 179 284"),
    ("run", 0, "2 81 85 93-94 178 285-286"),
    ("jump", 0, "126"),
    ("fall", 0, "6-8 17-19 46-47 92 108 110-111 113 141-142 148-150 163-166 262"),
    ("land", 0, "3 9 97 139 147 294"),
    ("fly_start", 0, "22 25"), ("fly", 0, "23 26"), ("fly_end", 0, "24 27"),
    ("aim_strafe", 0, "58-61 63 65 279-281 233-234 237 241 245 247"), ("aim_back", 0, "62 66 278 238 243"),
    ("aim_idle", 0, "190-191 253-254"), ("aim_run", 0, "257 259"), ("aim_fall", 0, "268 271"), ("aim_fly", 0, "201 204"), ("aim_hang", 0, "195-196 200 269"),
    ("throw_idle_right", 0, "192 255"), ("follow_idle_right", 0, "189"), ("throw_idle_left", 0, "193 252"), ("follow_idle_left", 0, "194"),
    ("throw_run_right", 0, "248 258"), ("follow_run_right", 0, "249"), ("throw_run_left", 0, "251 256"), ("follow_run_left", 0, "250"),
    ("throw_strafe_right", 0, "220 229 231 235 239 242"), ("follow_strafe_right", 0, "219 223 228"),
    ("throw_strafe_left", 0, "216 218 222 232 236 244"), ("follow_strafe_left", 0, "217 224 227"),
    ("throw_back_right", 0, "230 240"), ("follow_back_right", 0, "221"), ("throw_back_left", 0, "226 246"), ("follow_back_left", 0, "225"),
    ("throw_fall_right", 0, "212 270"), ("follow_fall_right", 0, "215"), ("throw_fall_left", 0, "213 267"), ("follow_fall_left", 0, "214"),
    ("throw_fly_right", 0, "203 276"), ("follow_fly_right", 0, "202 273"), ("throw_fly_left", 0, "272 275"), ("follow_fly_left", 0, "274 277"),
    ("throw_hang_right", 0, "197 199 265-266"), ("follow_hang_right", 0, "198 264"),
    ("hit", 0, "161"), ("hit_in_air", 0, "162"), ("trick", 0, "138"),
    ("squash_start", 0, "169"), ("squash", 0, "168"), ("squash_end", 0, "146"),
)
# Rayman 3 has no move of his for these, and he does as Rayman does
FOLLOWED = " ".join((
    body_bones.FOLLOWED,
    "11 14-16 20-21 28-30 134-137",                         # by his hands
    "32-45 72-75",                                          # climbing, swinging
    "4 86-88 90 109 112 144 183 186 282-283",               # jumping, with his somersault
    "95-96 155-160 167 171-176 260-261 287-289"))           # sliding


def read_mesh(level, place):
    """points, normals, uvs, triangles (3 points, 3 uvs), per point [(bone, weight)], bones (start, axes), at his size here"""
    pointers, count = level.pointers, level.half(place + 20)
    elements = {}
    for i, kind in enumerate(level.halves(pointers[place], level.half(place + 22))):
        elements.setdefault(kind, pointers[pointers[place + 4] + 4 * i])
    mesh, skin = elements[TRIANGLE_ELEMENT], elements.get(BONE_ELEMENT)
    weights, bones = [[] for _ in range(count)], []
    if skin is not None:
        for i in range(level.half(skin + 8)):
            entry = pointers[skin] + 8 * i
            shares = pointers[entry]
            weights[level.half(entry + 4)] = [(level.data[shares + 4 * k + 2], level.half(shares + 4 * k) / 65535) for k in range(level.data[entry + 6])]
        for i in range(level.data[skin + 10]):
            bone = pointers[skin + 4] + 56 * i
            bones.append((tuple(SIZE * x for x in level.floats(bone, 3)), tuple(level.floats(bone + 12 + 12 * k, 3) for k in range(3))))
    for own in weights:
        rest = 1 - sum(weight for _, weight in own)
        # what no bone holds follows the mesh itself
        if rest > SMALL_WEIGHT:
            own.append((0, rest))
    rows = [level.halves(pointers[mesh + 12] + 6 * k, 3) + level.halves(pointers[mesh + 16] + 6 * k, 3) for k in range(level.half(mesh + 4))]
    points, normals = ([level.floats(pointers[place - k] + 12 * i, 3) for i in range(count)] for k in (16, 12))
    uvs = [level.floats(pointers[mesh + 24] + 8 * i, 2) for i in range(level.half(mesh + 6))]
    return [tuple(SIZE * x for x in point) for point in points], normals, uvs, rows, weights, bones


def merged(body, *others):
    """One model of a body and of meshes that move as a whole, each on a bone of its own after the body's"""
    points, normals, uvs, triangles, weights, bones = (list(rows) for rows in body)
    for own_points, own_normals, own_uvs, own_triangles, _, _ in others:
        at, at_uv = len(points), len(uvs)
        points += own_points
        normals += own_normals
        uvs += own_uvs
        triangles += [tuple(i + at for i in face[:3]) + tuple(i + at_uv for i in face[3:]) for face in own_triangles]
        bones.append(((0.0, 0.0, 0.0), ((1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0))))
        weights += [[(len(bones), 1.0)] for _ in own_points]
    return points, normals, uvs, triangles, weights, bones


def struck(local, parents, own, own_parents, holds):
    """
    A frame with the upper body of one with the gun: the hem goes on, and the body stays where it is. holds: by his left
    hand he holds on meanwhile, and his body hangs as it hung
    """
    keeps = HEM_CHANNELS + ((BODY_CHANNEL, BALLOON_CHANNEL) + LEFT_ARM_CHANNELS if holds else ())
    upper = [channel for channel in own if channel in local and channel not in keeps]
    out = {**local, **{channel: own[channel] if channel != BODY_CHANNEL else (own[channel][0], local[channel][1]) for channel in upper}}
    return out, {**parents, **{channel: own_parents[channel] for channel in upper if channel in own_parents}}


class Mover:
    """makes the poses of the one body: for the mesh itself and each bone 3 rows of 4"""

    def __init__(self, moves, bones):
        self.moves, self.bones = moves, bones

    def is_shown(self, move, frame, channel):
        """a channel that has a mesh now"""
        shown = self.moves.row(self.moves.FRAME, move.first_frame + frame, "7H")[6]
        own = next((row for row in move.channels if row[1] == channel), None)
        if own is None:
            return False
        element, = self.moves.row(self.moves.SHOWN, own[3] + shown, "H")
        return element != NO_ELEMENT

    def pose(self, number, frame, strike=None, holds=False):
        """strike: a move and a frame whose upper body is laid over this one"""
        move = Move(self.moves, number)
        local, parents = move.frame(frame)
        if strike is not None:
            local, parents = struck(local, parents, *Move(self.moves, strike[0]).frame(strike[1]), holds)
        world = Move.world(local, parents)
        channel_of = {bone: channel for of, bone, channel, _ in move.links if of == BODY_CHANNEL}
        pose = [world[BODY_CHANNEL]]
        for i, (start, axes) in enumerate(self.bones):
            matrix, place = world[channel_of[i]]
            pose.append((product(matrix, turned(axes)), tuple(a / SIZE + b for a, b in zip(moved(matrix, start), place))))
        pose += [world[channel] if self.is_shown(move, frame, channel) else (HIDDEN, world[BODY_CHANNEL][1]) for channel in (GUN_CHANNEL, BALLOON_CHANNEL)]
        return [joined(matrix, tuple(SIZE * x for x in place)) for matrix, place in pose]


def raised(pose, by):
    return [rows[:2] + (rows[2][:3] + (rows[2][3] + by,),) for rows in map(tuple, pose)]


def at_height(poses, height):
    """each pose with his middle at a height"""
    return [raised(pose, height - pose[TRUNK][2][3]) for pose in poses]


def with_gun_on_back(model, pose):
    """a pose with his gun on his back instead of in his hand"""
    points, weights = model[0], model[4]
    back = max(point[1] for point, own in zip(posed(points, weights, pose), weights)
               if holder(own) not in (ON_BACK, AIR_BAG) and abs(point[0]) < SIZE * BACK_WIDTH and abs(point[2] - SIZE * BACK_HEIGHT) < SIZE * BACK_WIDTH)
    depth = max(point[1] for point, own in zip(points, weights) if holder(own) == ON_BACK)
    c, s = math.cos(ASLANT), math.sin(ASLANT)
    turn = (c, 0.0, s), (0.0, 1.0, 0.0), (-s, 0.0, c)
    middle = moved(turn, (0.0, 0.0, SIZE * GUNS_MIDDLE))
    pose = list(pose)
    pose[ON_BACK] = joined(turn, (pose[TRUNK][0][3] - middle[0], back + depth, SIZE * BACK_HEIGHT - middle[2]))
    return pose


def middle_of(model, pose, bone):
    held = [(point, own) for point, own in zip(model[0], model[4]) if holder(own) == bone]
    points = posed(*zip(*held), pose)
    return tuple(sum(point[i] for point in points) / len(points) for i in range(3))


def muzzle(model, pose):
    """the middle of the end of his gun, which is the far one of its points"""
    points = [(point, own) for point, own in zip(model[0], model[4]) if holder(own) == ON_BACK]
    far = max(point[2] for point, _ in points)
    end = posed(*zip(*[(point, own) for point, own in points if point[2] > far - MUZZLE_RIM]), pose)
    return tuple(sum(point[i] for point in end) / len(end) for i in range(3))


def spun(pose, pivot, aside, up):
    """a pose turned about a point: to its side, and with the gun up"""
    (c, s), (d, t) = ((math.cos(angle), math.sin(angle)) for angle in (aside, up))
    turn = product(((c, -s, 0.0), (s, c, 0.0), (0.0, 0.0, 1.0)), ((1.0, 0.0, 0.0), (0.0, d, t), (0.0, -t, d)))
    out = []
    for rows in pose:
        matrix, place = tuple(row[:3] for row in rows), tuple(row[3] for row in rows)
        out.append(joined(product(turn, matrix), plus(moved(turn, minus(place, pivot)), pivot)))
    return out


def pointed(model, pose, pivot, ball, pitches):
    """how far he turns about the pivot for a muzzle on the ball's way: aside, and up if he may. ball: aside and up"""
    aside = up = 0.0
    for _ in range(AIM_ROUNDS):
        x, y, z = muzzle(model, spun(pose, pivot, aside, up))
        reach = math.hypot(x - pivot[0], y - pivot[1])
        aside += (ball[0] - x) / reach
        up += (ball[1] - z) / reach if pitches else 0.0
    return aside, up


def sides_of(base):
    return [(side, ASIDE.get(base, {}).get(side, aside)) for side, aside in SIDES if side in ASIDE.get(base, dict(SIDES))]


def move_names():
    """in the order of the file"""
    names = [move[0] for move in MOVES] + ["wait", "carry"]
    for base, *_ in SHOT_BASES:
        names += ["aim_" + base] + [part + "_" + base + "_" + side for side, _ in sides_of(base) for part in ("throw", "follow")]
    return names


class Body:
    """Him ready to be written: the model, the moves above, each (name, flags, poses, speed over the ground); sources: of each pose its move and frame."""

    def __init__(self, moves, body, gun, balloon):
        """moves: his own; the others: his meshes, as read_mesh gives them"""
        if [len(mesh[5]) for mesh in (body, gun, balloon)] != [BONES, 0, 0]:
            raise ValueError("his meshes do not have the bones they should have")
        self.numbers, self.mover = moves, Mover(moves, body[5])
        self.model = merged(body, gun, balloon)
        self.moves, self.sources = [], []
        for name, parts, flags in MOVES:
            self.add(name, flags, self.frames_of(parts))
        calm = self.frames_of(MOVES[0][1])
        waits = [at for parts in (THINKS, RESTLESS, SLEEPS, CRY) for at in self.frames_of(parts) + RESTS * calm]
        self.add("wait", LOOPS | STANDS, waits)
        rests = body_bones.with_palms_in(self.model, self.moves[0][2][0], LIMBS, PALMS)
        self.keep("carry", LOOPS, [with_gun_on_back(self.model, rests)], [calm[0]])
        for base, number, height in SHOT_BASES:
            self.add_shots(base, number, height)
        if [move[0] for move in self.moves] != move_names():
            raise ValueError("the moves are not in the order of the states' table")

    def frames_of(self, parts):
        return [(number, frame) for number, frames in parts for frame in (frames or range(Move(self.numbers, number).frames))]

    def keep(self, name, flags, poses, frames):
        self.moves.append((name, flags, poses, SPEEDS.get(name.replace("aim_", ""), 0.0) if flags & LOOPS else 0.0))
        self.sources.append(frames)

    def add(self, name, flags, frames):
        """frames: of his own moves, each with its number"""
        poses = [self.mover.pose(*at) for at in frames]
        self.keep(name, flags, self.placed(poses, flags), frames)

    @staticmethod
    def placed(poses, flags):
        """on the ground his own moves are as high as they should be"""
        return poses if flags & STANDS else at_height(poses, IN_AIR)

    def hanging(self, poses):
        """from his balloon to what Rayman hangs on"""
        return [pose[:AIR_BAG] + [joined(HIDDEN, HOLD)] for pose in held_at(self.model, poses, LEFT_FIST, HOLD)]

    def add_shots(self, base, number, height):
        """the moves of a shot over one of his own"""
        length, aims = Move(self.numbers, number).frames, Move(self.numbers, AIMS).frames
        in_air, by_hand, calm = base in ("fall", "fly", "hang"), base in ("fly", "hang"), number == AIMS

        def made(first, strikes):
            # the hem goes on from part to part
            under = [(number, (first + i) * (-1 if base == "back" else 1) % length) for i in range(len(strikes))]
            poses = [self.mover.pose(*strike) if calm else self.mover.pose(*at, strike, by_hand) for at, strike in zip(under, strikes)]
            return self.hanging(poses) if base == "hang" else self.placed(poses, 0 if in_air else STANDS), under

        self.keep("aim_" + base, LOOPS, *made(0, [(AIMS, i * aims // length) for i in range(length)]))
        parts = [("throw", *made(0, THROW), POINTS[0]), ("follow", *made(len(THROW), FOLLOW), POINTS[1])]
        aiming = parts[0][1][BALL_LEAVES]
        pivot = middle_of(self.model, aiming, LEFT_FIST if by_hand else TRUNK)
        for side, aside in sides_of(base):
            turn = pointed(self.model, aiming, pivot, (aside, height), not calm)
            for part, poses, under, shares in parts:
                self.keep(part + "_" + base + "_" + side, 0, [spun(pose, pivot, *(share * angle for angle in turn)) for pose, share in zip(poses, shares)], under)


def state_table():
    return body_moves.state_table(STATES + (("idle", 0, FOLLOWED),), move_names())


def follow_sections(body):
    """what the game needs to have him do as Rayman does"""
    carry = move_names().index("carry")
    bones = body_bones.bone_section(body.model, body.moves[carry][2][0], carry, TRUNKS, LIMBS)
    return (b"BONE", bones), (b"FOLW", body_bones.follow_section(sorted(states_in(FOLLOWED))))
