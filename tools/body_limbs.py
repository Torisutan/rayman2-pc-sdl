"""Arms and legs for the bodies of the tools/body_*.py: which bones they have and where their joints are in a pose.

A model is points, normals, uvs, triangles, per point its bones with their weights, and the bones (start, axes); a pose
has 3 rows of 4 for the mesh itself and for each bone.
"""
import typing

from body_matrix import joined, minus, moved, plus, split


class Limb(typing.NamedTuple):
    """bones: from the body to the one that touches things; along: what goes along with that one"""
    bones: tuple
    along: tuple = ()
    foot: bool = False
    hangs: bool = True      # on the body; or on nothing, as Globox's feet
    low: bool = False       # a short leg, straight to its side


def two(left, right, **kind):
    return Limb(*left, **kind), Limb(*right, **kind)


def joints(bones):
    """where each bone turns, in the model as it was made"""
    return [None] + [tuple(-sum(axes[i][k] * start[k] for k in range(3)) for i in range(3)) for start, axes in bones]


def rest_of(model):
    rest = joints(model[5])
    rest[0] = (0.0, 0.0, 0.0)
    return rest


def places_of(pose, bones, rest):
    return {bone: plus(moved(split(pose[bone])[0], rest[bone]), split(pose[bone])[1]) for bone in bones}


def put_by(pose, point, own, rows=range(3)):
    """where a pose puts a point of a model; rows: which of aside, ahead and up"""
    return tuple(sum(weight * (sum(pose[bone][i][k] * point[k] for k in range(3)) + pose[bone][i][3]) for bone, weight in own) for i in rows)


def posed(points, weights, pose):
    return [put_by(pose, point, own) for point, own in zip(points, weights)]


def holder(own):
    """the bone that holds most of a point"""
    return max(own, key=lambda pair: pair[1])[0]


def rows(matrix, place, rest):
    """the matrix that turns about a joint and puts that at a place"""
    return joined(matrix, minus(place, moved(matrix, rest)))
