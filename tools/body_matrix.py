"""Sums with vectors and matrices of 3 rows, for the tools that make moves."""
import math


def product(a, b):
    return tuple(tuple(sum(a[i][k] * b[k][j] for k in range(3)) for j in range(3)) for i in range(3))


def moved(matrix, vector):
    return tuple(sum(matrix[i][k] * vector[k] for k in range(3)) for i in range(3))


def turned(matrix):
    return tuple(zip(*matrix))


def split(rows):
    """3 rows of 4 as a matrix and a place"""
    return tuple(row[:3] for row in rows), tuple(row[3] for row in rows)


def joined(matrix, place):
    """the other way round: a matrix and a place as 3 rows of 4"""
    return tuple(row + (x,) for row, x in zip(matrix, place))


def shifted(pose, by):
    """every bone of a pose put elsewhere"""
    return [tuple(row[:3] + (row[3] + x,) for row, x in zip(rows, by)) for rows in pose]


def minus(a, b):
    return tuple(x - y for x, y in zip(a, b))


def plus(a, b):
    return tuple(x + y for x, y in zip(a, b))


def scaled(a, by):
    return tuple(x * by for x in a)


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def cross(a, b):
    return tuple(a[(i + 1) % 3] * b[(i + 2) % 3] - a[(i + 2) % 3] * b[(i + 1) % 3] for i in range(3))


def turn_to(a, b):
    """the shortest turn from the direction a to b"""
    a, b = scaled(a, 1 / math.hypot(*a)), scaled(b, 1 / math.hypot(*b))
    axis, cosine = cross(a, b), dot(a, b)
    by = 1 / max(1e-6, 1 + cosine)
    x, y, z = axis
    return ((1 - by * (y * y + z * z), by * x * y - z, by * x * z + y), (by * x * y + z, 1 - by * (x * x + z * z), by * y * z - x),
            (by * x * z - y, by * y * z + x, 1 - by * (x * x + y * y)))


def unturned(matrix):
    """the inverse"""
    a, b, c = matrix
    whole = dot(a, cross(b, c))
    return turned(tuple(scaled(row, 1 / whole) for row in (cross(b, c), cross(c, a), cross(a, b))))


def matrix_of(quaternion):
    length = math.sqrt(sum(v * v for v in quaternion)) or 1.0
    x, y, z, w = (v / length for v in quaternion)
    return ((1 - 2 * (y * y + z * z), 2 * (x * y - w * z), 2 * (x * z + w * y)),
            (2 * (x * y + w * z), 1 - 2 * (x * x + z * z), 2 * (y * z - w * x)),
            (2 * (x * z - w * y), 2 * (y * z + w * x), 1 - 2 * (x * x + y * y)))


def between(a, b, ratio):
    return tuple(x * (1 - ratio) + y * ratio for x, y in zip(a, b))


def between_turns(a, b, ratio):
    sign = -1 if sum(x * y for x, y in zip(a, b)) < 0 else 1
    return between(a, tuple(sign * v for v in b), ratio)
