"""Moves of one Rayman Arena character on the body of another (for tools/arena_body.py).

Dark Globox is in the battles only, which have no strafing, no pulling up and one way to go. Globox has the same build
with fewer bones, and both models stand alike with their arms out: so what a move of Globox's does to a bone, from
there, is done to the bone of Dark Globox at that place. The places follow from his own lengths, from the belly up;
his legs, which have a knee more, reach for where Globox's feet go.
"""
import math

from body_limbs import holder, joints, rows
from body_matrix import dot, minus, moved, plus, product, scaled, shifted, split, turn_to, unturned

# per bone of Dark Globox, those above it first: the one that holds it, and Globox's at that place
BELLY = 23
TREE = ((23, 0, 17), (21, 23, 17), (22, 23, 16), (20, 22, 16), (3, 20, 3), (12, 3, 3), (13, 12, 3), (14, 3, 3), (15, 3, 3),
        (4, 22, 4), (1, 4, 1), (10, 1, 8), (6, 10, 6), (5, 22, 5), (2, 5, 2), (11, 2, 9), (7, 11, 7))
# hip, knee and foot, and Globox's foot
LEGS = ((8, 18, 16, 12), (9, 19, 17, 13))
CHEST = 22
ABOVE_BELLY = frozenset(bone for bone, _, _ in TREE) - {BELLY, 21}
# the middle of what each hand holds
HANDS, LENDERS_HANDS = (6, 7), (6, 7)
ALMOST = 0.9999


def knee_of(hip, foot, upper, lower, ahead):
    """where the knee is, bent ahead; and the foot, as far as the leg reaches"""
    way = minus(foot, hip)
    far = math.hypot(*way) or 1e-6
    reach = min(max(far, abs(upper - lower) / ALMOST), (upper + lower) * ALMOST)
    along = scaled(way, 1 / far)
    foot = plus(hip, scaled(along, reach))
    middle = (upper * upper - lower * lower + reach * reach) / (2 * reach)
    aside = minus(ahead, scaled(along, dot(ahead, along)))
    aside = scaled(aside, 1 / (math.hypot(*aside) or 1.0))
    return plus(plus(hip, scaled(along, middle)), scaled(aside, math.sqrt(max(0.0, upper * upper - middle * middle)))), foot


def carried_over(bones, lenders_bones, poses, own=None):
    """
    The poses of a lender's move for these bones. own: poses of these bones themselves, one for each; what is above
    the belly is turned as in those
    """
    rest, lenders_rest = joints(bones), joints(lenders_bones)
    out = []
    for i, pose in enumerate(poses):
        lent = [split(own_rows) for own_rows in pose]
        turns, places = {}, {}

        def lenders_place(bone):
            return plus(moved(lent[bone][0], lenders_rest[bone]), lent[bone][1])

        own_turns = [split(own_rows)[0] for own_rows in own[i]] if own else None
        for bone, holder, like in TREE:
            turns[bone] = lent[like][0]
            if own and bone in ABOVE_BELLY:
                # the chest itself leans with the belly
                against = CHEST if bone != CHEST else BELLY
                turns[bone] = product(product(turns[against], unturned(own_turns[against])), own_turns[bone])
            if holder:
                places[bone] = plus(places[holder], moved(turns[holder], minus(rest[bone], rest[holder])))
            else:
                places[bone] = plus(rest[bone], minus(lenders_place(like), lenders_rest[like]))
        for hip, knee, foot, like in LEGS:
            places[hip] = plus(places[BELLY], moved(turns[BELLY], minus(rest[hip], rest[BELLY])))
            turns[foot] = lent[like][0]
            goal = plus(rest[foot], minus(lenders_place(like), lenders_rest[like]))
            upper, lower = minus(rest[knee], rest[hip]), minus(rest[foot], rest[knee])
            places[knee], places[foot] = knee_of(places[hip], goal, math.hypot(*upper), math.hypot(*lower), moved(turns[foot], (0.0, -1.0, 0.0)))
            for bone, end, way in ((hip, knee, upper), (knee, foot, lower)):
                leaning = moved(turns[BELLY], way)
                turns[bone] = product(turn_to(leaning, minus(places[end], places[bone])), turns[BELLY])
        turns[0], places[0], rest[0] = turns[BELLY], places[BELLY], rest[BELLY]
        out.append([rows(turns[bone], places[bone], rest[bone]) for bone in range(len(bones) + 1)])
    return out


def middle_of(model, pose, hands):
    """the middle of what the hands hold of a model"""
    points = [(point, own) for point, own in zip(model[0], model[4]) if holder(own) in hands]
    total = [0.0, 0.0, 0.0]
    for point, own in points:
        for bone, weight in own:
            matrix, place = split(pose[bone])
            total = [x + weight * y for x, y in zip(total, plus(moved(matrix, point), place))]
    return scaled(total, 1 / len(points))


def with_hands_of(model, poses, lender, lenders_poses):
    """The whole move put so that on average its hands are where the lender's are, on the ledge"""
    shift = [0.0, 0.0, 0.0]
    for pose, lent in zip(poses, lenders_poses):
        shift = plus(shift, minus(middle_of(lender, lent, LENDERS_HANDS), middle_of(model, pose, HANDS)))
    shift = scaled(shift, 1 / len(poses))
    return [shifted(pose, shift) for pose in poses]
