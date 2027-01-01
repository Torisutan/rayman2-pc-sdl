"""What the port needs to know of a character's bones to have it do as Rayman does (GLI/GLI_bodymoves.c).

Which bone hangs on which, which ones are arms and legs, and how large the character is against Rayman. The poses
themselves are made by the game.
"""
import math
import struct
import typing

from body_limbs import holder, places_of, put_by, rest_of
from body_matrix import cross, dot, joined, minus, moved, plus, product, scaled, split, turn_to, turned

# The states of his in which a body does as Rayman does, when it has no better move of its own
FOLLOWED = ("10 130-133 "                     # under a net
            "48-57 67-69 76 80 82-84 98 116-117 143 188 205-211 290-293 "     # in water
            "99-107 114-115 151-152 154 "     # with a keg
            "119-125 127 "                    # between two walls
            "89 91 263")                      # and away from them

NO_FATHER = 0xFF
ALONG, AS_TORSO, AS_HEAD, AS_FOOT = range(4)
IDLES = 2
ARM, LEG = range(2)

# Rayman's torso above the ground as he stands, and the barrel he carries: its middle, radius, half its length
RAYMANS_TORSO = 0.93
BARREL_HEIGHT, BARREL_RADIUS, BARREL_HALF = 1.57, 0.62, 0.70
PRESSED = 0.10          # how deep the barrel may be in who holds it
SPIKES = 0.03           # the part of a body that does not count for that: the tips of hair and ears
GRIP = 0.45             # the hand on the barrel, from the barrel's middle
PALM = 0.10             # from the barrel to the hand's joint
STEP_BACK = 0.18        # further than where it stands with a barrel, before it leans
STRETCH = 1.45          # an arm grows this much longer at most
LOOSE_STRETCH = 5.0     # when there is no arm to be seen
FOREARM = 0.0, -0.9, 0.4     # as it goes to a barrel: ahead and up
HANGS_BELOW = 1.36      # Rayman's torso below the hand he hangs by


class Trunk(typing.NamedTuple):
    """
    waist, chest: the bones its legs and its arms hang on; hangs: what each other bone hangs on that is in no arm or leg;
    still: the arms, by their first bone, that only go along; loose: its hands hang on nothing and get to where Rayman's are
    """
    waist: int
    chest: int
    head: int
    hangs: dict
    idles: tuple = ()
    still: tuple = ()
    loose: bool = False


def in_the_game(limb):
    """a limb as the game bends it: a foot that hangs on nothing, or nearly, is moved as a whole"""
    return limb if limb.hangs and not limb.low else limb._replace(bones=limb.bones[:1], along=limb.bones[1:] + limb.along)


def fathers_of(trunk, limbs, count):
    above = {trunk.waist: NO_FATHER, **trunk.hangs}
    for limb in limbs:
        above[limb.bones[0]] = trunk.waist if limb.foot else trunk.chest
        above.update(zip(limb.bones[1:], limb.bones))
        above.update((bone, limb.bones[-1]) for bone in limb.along)
    if sorted(above) != list(range(count)):
        raise ValueError("bones that hang on nothing: %s" % (set(range(count)) ^ set(above)))
    return [above[bone] for bone in range(count)]


def sizes_of(model, pose, trunk, limbs):
    """GLI_tdstSkinSizes of who stands in this pose"""
    places = places_of(pose, range(len(pose)), rest_of(model))
    waist = places[trunk.waist]
    arm = max((limb for limb in limbs if not limb.foot), key=lambda limb: len(limb.bones)).bones
    reach = sum(math.dist(places[a], places[b]) for a, b in zip(arm, arm[1:]))
    hands = {bone for limb in limbs if not limb.foot for bone in limb.bones + limb.along}
    front = sorted(waist[1] - y for y, z in (put_by(pose, point, own, (1, 2)) for point, own in zip(model[0], model[4]) if holder(own) not in hands)
                   if abs(z - BARREL_HEIGHT) < BARREL_RADIUS - PRESSED)
    behind = BARREL_HALF - PRESSED + front[int((len(front) - 1) * (1 - SPIKES))]
    feet = [places[limb.bones[0] if len(limb.bones) == 1 else limb.bones[-1]] for limb in limbs if limb.foot]
    legs = waist[2] - sum(place[2] for place in feet) / len(feet)
    hangs, stretch = (HANGS_BELOW, LOOSE_STRETCH) if trunk.loose else (reach + places[arm[0]][2] - waist[2], STRETCH)
    return (waist[2] - RAYMANS_TORSO, waist[2], 1.0 if trunk.loose else reach, legs / RAYMANS_TORSO, hangs, min(1.0, legs / RAYMANS_TORSO),
            max(0.0, sum(abs(place[0]) for place in feet) / len(feet) - 0.15), sum(place[2] for place in feet) / len(feet), stretch,
            behind, behind + STEP_BACK, BARREL_RADIUS + PALM, GRIP, 0.1)


def with_palms_in(model, pose, limbs, palms):
    """
    A pose to follow Rayman from, with each hand so that its palm is on a barrel when he carries one: straight on from
    the arm, and to the other hand. In the game a hand only goes along with its forearm, which is turned the shortest
    way from this pose. palms: where a palm looks to in the model as it was made, by the last bone of the arm
    """
    pose, rest = list(pose), rest_of(model)
    for limb in limbs:
        if limb.foot or limb.bones[-1] not in palms:
            continue
        hand = {limb.bones[-1], *limb.along}
        places = places_of(pose, limb.bones, rest)
        wrist, elbow = places[limb.bones[-1]], places[limb.bones[-2]]
        points = [put_by(pose, point, own) for point, own in zip(model[0], model[4]) if holder(own) in hand]
        fingers = tuple(sum(point[i] for point in points) / len(points) - wrist[i] for i in range(3))
        palm = moved(split(pose[limb.bones[-1]])[0], palms[limb.bones[-1]])
        carries = product(turned(frame_of(FOREARM, (-wrist[0], 0.0, 0.0))), frame_of(fingers, palm))
        turn = product(turned(turn_to(minus(wrist, elbow), FOREARM)), carries)
        for bone in hand:
            matrix, place = split(pose[bone])
            pose[bone] = joined(product(turn, matrix), plus(moved(turn, minus(place, wrist)), wrist))
    return pose


def frame_of(along, aside):
    """three ways square to each other, in rows: the first one, what the second has beside it, and the third"""
    along = scaled(along, 1 / math.hypot(*along))
    aside = minus(aside, scaled(along, dot(aside, along)))
    aside = scaled(aside, 1 / math.hypot(*aside))
    return along, aside, cross(along, aside)


def bone_section(model, pose, rest_move, trunk, limbs):
    limbs = [in_the_game(limb) for limb in limbs if limb.bones[0] not in trunk.still]
    places = places_of(pose, range(len(pose)), rest_of(model))
    turns = {trunk.waist: AS_TORSO, trunk.head: AS_HEAD, **{limb.bones[-1]: AS_FOOT for limb in limbs if limb.foot}}
    data = struct.pack("<2I14f", rest_move, len(limbs), *sizes_of(model, pose, trunk, limbs))
    for bone, (father, joint) in enumerate(zip(fathers_of(trunk, limbs, len(pose)), rest_of(model))):
        data += struct.pack("<4B3f", father, turns.get(bone, ALONG), IDLES if bone in trunk.idles else 0, 0, *joint)
    for limb in limbs:
        bones = tuple(limb.bones) + (0,) * (4 - len(limb.bones))
        side = int(sum(places[bone][0] for bone in limb.bones) > 0)
        data += struct.pack("<8B", LEG if limb.foot else ARM, side, len(limb.bones), 0, *bones)
    return data


def follow_section(states):
    return struct.pack("<I", len(states)) + b"".join(struct.pack("<I", state) for state in states)
