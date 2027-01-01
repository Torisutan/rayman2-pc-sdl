"""Moves of the characters of Ubisoft's later games, such as Rayman Arena, for a body in a skin file, and its sections.

A move is a list of channels, each with a position, a rotation and a scale between two keys, hung under each other anew
in every frame. A bone follows a channel. The file is described in tools/skin_file.py.
"""
import math
import struct

from body_limbs import holder, posed
from body_matrix import between, between_turns, cross, dot, joined, matrix_of, moved, product, shifted, turned

# A key's marks: no turn, no turn of the stretch, no stretch; the last one, which stays or goes on to the first
NO_TURN, NO_STRETCH_TURN, NO_STRETCH, KEY_STAYS, KEY_LOOPS = 0x10, 0x20, 0x40, 0x80, 0x200
FRAMES_PER_SECOND = 30.0
ROOT = 2            # the channel all others hang on
BLOWN_UP = 1.2      # more than the squash and stretch of a step or a breath
ON_FLOOR = 0.06
LOOPS, STANDS = 1, 2        # begins again at its end; its feet are on the ground
RAYMAN_STATES = 312
RESTS = 4           # times the idle follows the wait: Rayman dribbles as long as he is left alone
# Rayman's shot is a state that throws, in which the ball leaves after a tenth of a second, and one that follows
# through, a fifth of a second each; then the same with his other hand
SHOT_STEPS = 6
SHOT_LEAVES = 3
SHOT_PARTS = "throw", "follow", "throw_again", "follow_again"


class Tables:
    """One character's moves of one set: everything but the keys in data, those in keys."""
    MOVE, VECTOR, QUATERNION, PARENT, ELEMENT, FRAME, CHANNEL, SHOWN, KEY_OF_FRAME = range(9)
    SIZES = 60, 12, 8, 4, 6, 14, 16, 2, 4
    ORDER = "<"         # of the bytes

    def __init__(self, data, places, keys, first_key, links):
        self.data, self.places, self.keys, self.first_key, self.links = data, places, keys, first_key, links

    def row(self, table, index, form):
        return struct.unpack_from(self.ORDER + form, self.data, self.places[table] + self.SIZES[table] * index)

    def key(self, index):
        frame, mask, turn, stretch_turn, stretch, position, _ = struct.unpack_from(self.ORDER + "6Hh", self.keys, self.first_key + 14 * index)
        return frame, mask, turn, stretch_turn, stretch, position


class Move:
    def __init__(self, moves, number):
        self.moves = moves
        head = moves.row(Tables.MOVE, number, "28H")
        self.links = [struct.unpack_from(moves.ORDER + "4H", moves.data, moves.links + 8 * (head[25] + i)) for i in range(head[6])]
        self.first_frame, first_channel = head[26:28]
        self.frames, self.events = head[8], head[12]
        self.channels = [moves.row(Tables.CHANNEL, first_channel + i, "HHHHIHH") for i in range(head[7])]

    def told_by(self, number):
        """what the lists of events in the levels know a move by"""
        return self.frames, len(self.channels), number, self.events

    def local(self, channel, frame):
        moves = self.moves
        first = moves.row(Tables.KEY_OF_FRAME, channel[4], "I")[0]
        index = moves.row(Tables.KEY_OF_FRAME, channel[4] + frame, "I")[0]
        key = after = moves.key(index)
        ratio = 0.0
        if not key[1] & KEY_STAYS:
            after = moves.key(index + 1)
            ratio = (frame - key[0]) / max(1, after[0] - key[0])
        elif key[1] & KEY_LOOPS:
            after = moves.key(first)
            ratio = (frame - key[0]) / max(1, self.frames + after[0] - key[0])
        vector = lambda i: moves.row(Tables.VECTOR, i, "3f")
        turn = lambda of, i, none: (0.0, 0.0, 0.0, 1.0) if of[1] & none else tuple(v / 32767 for v in moves.row(Tables.QUATERNION, of[i], "4h"))
        # as Rayman 2's PlayAnim/a3x_int.c: the turn is the quaternion's inverse, the stretch's axes are not
        matrix = turned(matrix_of(between_turns(turn(key, 2, NO_TURN), turn(after, 2, NO_TURN), ratio)))
        if not (key[1] & NO_STRETCH and after[1] & NO_STRETCH):
            axes = matrix_of(between_turns(turn(key, 3, NO_STRETCH_TURN), turn(after, 3, NO_STRETCH_TURN), ratio))
            x, y, z = between(vector(key[4]), vector(after[4]), ratio)
            matrix = product(matrix, product(product(axes, ((x, 0, 0), (0, y, 0), (0, 0, z))), turned(axes)))
        return matrix, between(vector(key[5]), vector(after[5]), ratio)

    def frame(self, frame):
        """channel: its matrix and place on the channel that holds it; channel: that one"""
        _, _, count, first, *_ = self.moves.row(Tables.FRAME, self.first_frame + frame, "7H")
        parents = dict(self.moves.row(Tables.PARENT, first + i, "HH") for i in range(count))
        return {channel[1]: self.local(channel, frame) for channel in self.channels}, parents

    @staticmethod
    def world(local, parents):
        """channel: its matrix and place in the character's space"""
        done = {}

        def place(channel, depth=0):
            if channel not in done:
                matrix, position = local[channel]
                if parents.get(channel) in local and depth < len(local):
                    above, start = place(parents[channel], depth + 1)
                    matrix, position = product(above, matrix), tuple(a + b for a, b in zip(moved(above, position), start))
                done[channel] = matrix, position
            return done[channel]

        for channel in local:
            place(channel)
        return done

    def poses(self, bones, frames=None, over=None, hand=None):
        """
        For every frame, or those of a list, the matrix (3 rows of 4) of the mesh itself and of each bone; None: not
        a move of the body. over: a move of some channels only and its frame for each of the list, laid over this one;
        hand: the bone of one that holds on meanwhile, so that its arm and the trunk stay this move's
        """
        frames = range(self.frames) if frames is None else frames
        meshes = [link[0] for link in self.links]
        if not meshes:
            return None
        mesh = max(sorted(set(meshes)), key=meshes.count)
        channel_of = {bone: channel for owner, bone, channel, _ in self.links if owner == mesh}
        if any(i not in channel_of for i in range(len(bones))):
            return None
        poses = []
        for i, frame in enumerate(frames):
            local, parents = self.frame(frame)
            if over is not None:
                still = what_holds(channel_of[hand - 1], parents) if hand else ()
                sizes = {channel: size_of(matrix) for channel, (matrix, _) in self.world(local, parents).items()}
                local, parents = laid_over(local, parents, *over[0].frame(over[1][i]), still, sizes)
            world = self.world(local, parents)
            if mesh not in world or any(channel_of[i] not in world for i in range(len(bones))):
                return None
            pose = [world[mesh]]
            for i, (start, axes) in enumerate(bones):
                matrix, position = world[channel_of[i]]
                pose.append((product(matrix, turned(axes)), tuple(a + b for a, b in zip(moved(matrix, start), position))))
            poses.append([joined(matrix, position) for matrix, position in pose])
        return poses


def size_of(matrix):
    """how many times as large a matrix makes things"""
    a, b, c = matrix
    return abs(dot(a, cross(b, c))) ** (1 / 3)


def what_holds(hand, parents):
    """the channels from a hand up: the arm and the trunk"""
    held = []
    while hand in parents and hand not in held:
        held.append(hand)
        hand = parents[hand]
    return held


def laid_over(local, parents, own, own_parents, still=(), sizes=None):
    """
    A frame with the channels of a move that has some only; where the character stands and what is still stay the
    frame's own. sizes: how large the frame has each channel. Globox blows himself up to fly: what hangs on such a
    channel is only turned by the other move, which knows nothing of that
    """
    out, own = dict(local), {channel: place for channel, place in own.items() if channel in local and channel != ROOT and channel not in still}
    for channel, (matrix, position) in own.items():
        if (sizes or {}).get(parents.get(channel), 1.0) > BLOWN_UP:
            before, position = local[channel]
            lengths, wanted = ([math.hypot(*(row[i] for row in rows)) for i in range(3)] for rows in (matrix, before))
            matrix = tuple(tuple(x * to / of for x, of, to in zip(row, lengths, wanted)) for row in matrix)
        out[channel] = matrix, position
    return out, {**parents, **{channel: own_parents[channel] for channel in own if channel in own_parents}}


def states_in(text):
    for part in text.split():
        first, _, last = part.partition("-")
        yield from range(int(first), int(last or first) + 1)


def state_table(states, names):
    """for each of Rayman's states the number of the move and the height. states: (name of the move, height, which states)"""
    table = [None] * RAYMAN_STATES
    for name, height, text in states:
        for state in states_in(text):
            if table[state] is not None:
                raise ValueError("state %d is in the table twice" % state)
            table[state] = names.index(name), height
    if None in table:
        raise ValueError("states without a move: %s" % [i for i, row in enumerate(table) if row is None])
    return table


def state_section(table):
    return struct.pack("<I", len(table)) + b"".join(struct.pack("<If", *row) for row in table)


def shot_frames(length, shot_length, leaves):
    """
    The moves of a shot over a move that goes round: (part, the frames of that move, the shot's). The legs go on
    from part to part and close after the last one, for a row of shots
    """
    first = max(0, leaves - SHOT_LEAVES)
    throw = [min(first + i, shot_length - 1) for i in range(SHOT_STEPS)]
    left = shot_length - 1 - throw[-1]
    follow = [throw[-1] + round(left * (i + 1) / SHOT_STEPS) for i in range(SHOT_STEPS)]
    steps = SHOT_STEPS * len(SHOT_PARTS)
    rounds = max(1, round(steps / length))
    under = [round(i * rounds * length / steps) % length for i in range(steps)]
    return [("aim", list(range(length)), [first] * length)] + [
        (part, under[i * SHOT_STEPS:(i + 1) * SHOT_STEPS], follow if part.startswith("follow") else throw) for i, part in enumerate(SHOT_PARTS)]


def with_rests(moves):
    """The moves with the idle after the wait, which then goes round"""
    idle, = (move[2] for move in moves if move[0] == "idle")
    return [(name, flags | LOOPS, poses + RESTS * idle, speed) if name == "wait" else (name, flags, poses, speed) for name, flags, poses, speed in moves]


def on_the_ground(model, poses, standing):
    """The move with the lowest point of the poses that stand at height 0: Arena lets some characters sink into the floor"""
    points, weights = model[0], model[4]
    lowest = min(point[2] for pose in standing for point in posed(points, weights, pose))
    return [[rows[:2] + (rows[2][:3] + (rows[2][3] - lowest,),) for rows in pose] for pose in poses]


def held_at(model, poses, bone, place):
    """The move with the middle of the points that the bone holds at one place in every pose"""
    held = [(point, own) for point, own in zip(model[0], model[4]) if holder(own) == bone]
    points, weights = zip(*held)
    out = []
    for pose in poses:
        now = posed(points, weights, pose)
        shift = [goal - sum(point[i] for point in now) / len(now) for i, goal in enumerate(place)]
        out.append(shifted(pose, shift))
    return out


def pace(model, poses):
    """How fast the ground passes under the feet of a move that goes round, in units a second"""
    points, weights = model[0], model[4]
    frames = [posed(points, weights, pose) for pose in poses]
    steps = []
    for before, after in zip(frames, frames[1:] + frames[:1]):
        floor = min(point[2] for point in before), min(point[2] for point in after)
        on_floor = [(a, b) for a, b in zip(before, after) if a[2] < floor[0] + ON_FLOOR and b[2] < floor[1] + ON_FLOOR]
        if on_floor and max(floor) < 2 * ON_FLOOR:
            steps.append(math.hypot(*(sum(b[i] - a[i] for a, b in on_floor) / len(on_floor) for i in range(2))))
    return sorted(steps)[len(steps) // 2] * FRAMES_PER_SECOND if steps else 0.0


def body_section(model):
    points, normals, uvs, triangles, weights, bones = model
    data = struct.pack("<4I", len(points), len(uvs), len(triangles), len(bones) + 1)
    for rows, form in ((points, "<3f"), (normals, "<3f"), (uvs, "<2f")):
        data += b"".join(struct.pack(form, *row) for row in rows)
    for own in weights:
        if len(own) > 3:
            raise ValueError("a point with more than three bones")
        own = own + [(0, 0.0)] * (3 - len(own))
        data += struct.pack("<4B3f", *(bone for bone, _ in own), 0, *(weight for _, weight in own))
    return data + b"".join(struct.pack("<6H", *face) for face in triangles)


def move_section(moves):
    data = struct.pack("<I", len(moves))
    for _, flags, poses, speed in moves:
        data += struct.pack("<II2f", len(poses), flags & LOOPS, FRAMES_PER_SECOND, speed)
    return data + b"".join(struct.pack("<4f", *row) for _, _, poses, _ in moves for pose in poses for rows in pose for row in rows)


def look_section(names):
    return struct.pack("<I", len(names)) + b"".join(struct.pack("<16sI", name.encode("ascii"), 0) for name in names)
