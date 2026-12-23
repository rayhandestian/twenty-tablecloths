#!/usr/bin/env python3
"""Exact checker for the coverings in certificates/. No floating point is used to decide anything.

A certificate places n unit polygons (side 1) and claims they cover a container.

  shape      "square" or "triangle", side 1, centred at the origin before it is moved.
             Edge normals point at angle 0 plus multiples of 360/sides before rotation.
  container  "square" or "triangle" with side `size` (bottom side horizontal), or "circle"
             with radius `size`; always centred at the origin.
  size       a fraction "p/q".
  pieces     [x, y, u] as fractions. The piece is rotated by the angle whose half has tangent
             u, so cos = (1-u^2)/(1+u^2) and sin = 2u/(1+u^2) are rational, then moved to (x, y).

Why the check proves a covering
  For every edge of every piece, every point of the edge that lies in the container is shown
  to be strictly inside another piece. Suppose some point p of the container were uncovered.
  Walk in a straight line from p to a covered point of the container. The first covered point
  x on the way lies on the boundary of a piece, so by the check it is strictly inside another
  piece, so points just before x are covered as well. That contradicts x being the first.

  Along an edge, "strictly inside another piece" and "strictly outside the container" are open
  intervals. The check is that these intervals together contain the whole closed edge.

Triangles need sqrt(3), so numbers a + b*sqrt(3) with rational a, b are used where needed.
"""
import json
import sys
from fractions import Fraction as F


class Q3:
    """a + b*sqrt(3) with rational a and b, compared exactly."""
    __slots__ = ("a", "b")

    def __init__(self, a, b=0):
        self.a, self.b = a, b

    @staticmethod
    def of(v):
        return v if isinstance(v, Q3) else Q3(F(v))

    def __add__(self, o): o = Q3.of(o); return Q3(self.a + o.a, self.b + o.b)
    def __sub__(self, o): o = Q3.of(o); return Q3(self.a - o.a, self.b - o.b)
    def __mul__(self, o): o = Q3.of(o); return Q3(self.a * o.a + 3 * self.b * o.b, self.a * o.b + self.b * o.a)
    __radd__, __rmul__ = __add__, __mul__
    def __rsub__(self, o): return Q3.of(o) - self
    def __neg__(self): return Q3(-self.a, -self.b)

    def __truediv__(self, o):
        o = Q3.of(o)
        d = o.a * o.a - 3 * o.b * o.b
        return Q3((self.a * o.a - 3 * self.b * o.b) / d, (self.b * o.a - self.a * o.b) / d)

    def sign(self):
        a, b = self.a, self.b
        if b == 0: return (a > 0) - (a < 0)
        if a == 0: return (b > 0) - (b < 0)
        if (a > 0) == (b > 0): return 1 if a > 0 else -1
        d = a * a - 3 * b * b          # opposite signs: the larger square wins
        return (1 if a > 0 else -1) if d > 0 else (1 if b > 0 else -1)

    def __lt__(self, o): return (self - o).sign() < 0
    def __gt__(self, o): return (self - o).sign() > 0
    def __le__(self, o): return (self - o).sign() <= 0
    def __ge__(self, o): return (self - o).sign() >= 0
    def __eq__(self, o): return (self - o).sign() == 0
    def __float__(self): return float(self.a) + float(self.b) * 3 ** 0.5


ROOT3 = Q3(F(0), F(1))
HALF = F(1, 2)
SQUARE_NORMALS = [(F(1), F(0)), (F(0), F(1)), (F(-1), F(0)), (F(0), F(-1))]
TRIANGLE_NORMALS = [(Q3(F(1)), Q3(F(0))), (Q3(-HALF), Q3(F(0), HALF)), (Q3(-HALF), Q3(F(0), -HALF))]


class Piece:
    """Convex polygon as normals n and offsets o: a point p is inside when n.p <= o for all edges."""

    def __init__(self, shape, x, y, u):
        d = 1 + u * u
        c, s = (1 - u * u) / d, 2 * u / d
        normals = SQUARE_NORMALS if shape == "square" else TRIANGLE_NORMALS
        h = HALF if shape == "square" else Q3(F(0), F(1, 6))   # distance from centre to edge
        self.n = [(c * a - s * b, s * a + c * b) for a, b in normals]
        self.o = [a * x + b * y + h for a, b in self.n]
        # edge k runs from its midpoint minus half the tangent to plus half the tangent
        self.edges = []
        for a, b in self.n:
            mx, my, tx, ty = x + h * a, y + h * b, -b, a
            self.edges.append(((mx - HALF * tx, my - HALF * ty), (tx, ty)))


def open_interval_inside(px, py, dx, dy, normals, offsets):
    """Parameters t with p + t*d strictly inside the polygon: (lo, hi), or None. None = unbounded."""
    lo = hi = None
    for (a, b), o in zip(normals, offsets):
        slope, room = a * dx + b * dy, o - (a * px + b * py)   # need slope * t < room
        if slope > 0:
            t = room / slope
            if hi is None or t < hi: hi = t
        elif slope < 0:
            t = room / slope
            if lo is None or t > lo: lo = t
        elif not room > 0:
            return None
    return None if lo is not None and hi is not None and not lo < hi else (lo, hi)


def outside_intervals(px, py, dx, dy, container, size):
    """Open sets of t for which p + t*d is strictly outside the container."""
    if container == "circle":
        # |p + t d|^2 - r^2 = t^2 + 2 B t + C, because d has length 1
        B, C = px * dx + py * dy, px * px + py * py - size * size
        if C - B * B > 0: return [(None, None)]                # the whole line misses the disc
        root = max(0.0, float(B * B - C)) ** 0.5
        out = []
        for side in (-1, 1):
            # a rational point just beyond the crossing; its position is then checked exactly
            for slack in (1e-15, 1e-14, 1e-13, 1e-12, 1e-11, 1e-10):
                t = F(-float(B) + side * (root + slack))
                beyond = t + B < 0 if side < 0 else t + B > 0
                if beyond and t * t + 2 * B * t + C > 0:
                    out.append((None, t) if side < 0 else (t, None))
                    break
        return out
    if container == "square":
        normals, h = SQUARE_NORMALS, size * HALF
    else:                                                      # bottom side horizontal
        normals = [(Q3(F(0)), Q3(F(-1))), (Q3(F(0), HALF), Q3(HALF)), (Q3(F(0), -HALF), Q3(HALF))]
        h = Q3(F(0), size / 6)
    inside = [None, None]                                      # closed interval of the container
    for a, b in normals:
        slope, room = a * dx + b * dy, h - (a * px + b * py)   # inside when slope * t <= room
        if slope > 0:
            t = room / slope
            if inside[1] is None or t < inside[1]: inside[1] = t
        elif slope < 0:
            t = room / slope
            if inside[0] is None or t > inside[0]: inside[0] = t
        elif room < 0:
            return [(None, None)]
    if inside[0] is not None and inside[1] is not None and inside[0] > inside[1]: return [(None, None)]
    return [(None, inside[0]), (inside[1], None)]


def covers_unit_interval(open_sets):
    """Do the open intervals together contain [0, 1]?"""
    at = F(0)
    while True:
        best = at
        for lo, hi in open_sets:
            if (lo is None or lo < at) and (hi is None or hi > at):  # contains the point `at`
                if hi is None or hi > 1: return True
                if hi > best: best = hi
        if not best > at: return False
        at = best


def check(cert):
    """True if the certificate proves its claim. Raises on malformed input."""
    shape, container, size = cert["shape"], cert["container"], F(cert["size"])
    if shape not in ("square", "triangle") or container not in ("square", "triangle", "circle") or size <= 0:
        raise ValueError("unknown shape or container")
    raw = [tuple(map(F, p)) for p in cert["pieces"]]
    if len(raw) != cert["n"]: raise ValueError("wrong number of pieces")
    pieces = [Piece(shape, *p) for p in raw]
    # one centre in the container gives the walk in the proof somewhere to go
    if not any(all(not (iv[0] is None and iv[1] is None) and not ((iv[0] is None or iv[0] < 0) and (iv[1] is None or iv[1] > 0))
                   for iv in outside_intervals(x, y, F(1), F(0), container, size)) for x, y, _ in raw):
        return False
    for i, p in enumerate(pieces):
        xi, yi, _ = raw[i]
        near = [j for j in range(len(pieces)) if j != i and (raw[j][0] - xi) ** 2 + (raw[j][1] - yi) ** 2 <= 2]
        for (px, py), (dx, dy) in p.edges:
            sets = outside_intervals(px, py, dx, dy, container, size)
            for j in near:                                     # pieces further apart cannot meet
                iv = open_interval_inside(px, py, dx, dy, pieces[j].n, pieces[j].o)
                if iv: sets.append(iv)
            if not covers_unit_interval(sets): return False
    return True


def main(paths):
    import glob
    import os
    paths = paths or sorted(glob.glob(os.path.join(os.path.dirname(os.path.abspath(__file__)), "certificates", "**", "*.json"), recursive=True))
    bad = 0
    for path in paths:
        cert = json.load(open(path))
        ok = check(cert)
        bad += not ok
        print(f"{'ok  ' if ok else 'FAIL'}  {cert['n']:2d} {cert['shape']}s cover a {cert['container']} of size {float(F(cert['size'])):.9f}  {os.path.basename(path)}")
    print(f"{len(paths) - bad} of {len(paths)} certificates verified")
    return 1 if bad or not paths else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
