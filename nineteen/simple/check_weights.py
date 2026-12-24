#!/usr/bin/env python3
"""Exact check of a weight certificate for covering a square with unit squares.

Claim checked:  a square of side greater than k cannot be covered by n unit squares.

The certificate puts whole-number weights on points of the square [0,k] x [0,k]. The points lie on
the grid of spacing 1/m. This program shows that an OPEN unit square, at any position and any tilt,
catches weight at most `cap`, and that the total weight is more than n * cap.

Why that proves the claim.  Suppose n closed unit squares cover a square of side s > k. Shrink the
picture by the factor k/s < 1. Now n closed squares of side k/s < 1 cover [0,k] x [0,k]. Each of them
fits inside an open unit square, so it catches weight at most cap. Every weighted point is covered,
so the total weight is at most n * cap. That contradicts the total.

Why finitely many tilts are enough.  A set of points fits in an open unit square tilted by t exactly
when, in the coordinates turned by t, all differences of two of its points are less than 1 in both
coordinates. (Lengths are counted in units of 1/m here, so "1" is m.) For a difference d = (a,b) this
can only change at tilts where a cos t + b sin t = +-m or -a sin t + b cos t = +-m. Between two
neighbouring critical tilts nothing changes. At a critical tilt itself the condition is stricter than
on one of its two sides or equal, because the differences vary continuously and the inequalities are
strict: whatever fits at a critical tilt also fits at all tilts close to it. So one tilt from each gap
between critical tilts is enough. Each sample has a rational tangent of half the tilt, so all
coordinates below are integers and no rounding occurs.

The critical tilts are found with 120 digits. cos t equals (m a +- b sqrt(r-m^2))/r with r = a^2+b^2
< 2 m^2 (or the same with a and b exchanged). Two different numbers of this kind differ by more than
1/(64 (4 m^4)^4), because the product of the difference with its conjugates, times the denominators, is a
non-zero integer. The program checks that all neighbours differ by more than that, or by less than
1e-100, in which case they are equal.
"""
import json, sys
from decimal import Decimal, getcontext
from fractions import Fraction
from bisect import bisect_left
getcontext().prec = 120

def critical(points, m):
    """tan(t/2) for all critical tilts t with 0 < t < 90 degrees, sorted, without repeats"""
    diffs = set()
    P = [(x, y) for x, y, w in points]
    for x, y in P:
        for u, v in P:
            a, b = u - x, v - y
            if m * m <= a * a + b * b < 2 * m * m: diffs.add((a, b))
    out = []
    for a, b in diffs:
        r = a * a + b * b
        root = Decimal(r - m * m).sqrt()
        # a cos t + b sin t = m.  The other three equations are this one for (-a,-b), (b,-a), (-b,a),
        # which have the same length; all four are tried so nothing depends on symmetry.
        for A, B in ((a, b), (-a, -b), (b, -a), (-b, a)):
            for s in (1, -1):
                c = (Decimal(m * A) + s * B * root) / r
                q = (Decimal(m * B) - s * A * root) / r      # sine
                if c > 0 and q > 0: out.append((q / (1 + c), c))
    out.sort()
    sep = Decimal(1) / (64 * Decimal(4 * m ** 4) ** 4)
    res = []
    for t, c in out:
        if res:
            d = abs(res[-1][1] - c)
            if d < Decimal(10) ** -100: continue
            assert d > sep, "two critical tilts too close to tell apart"
        res.append((t, c))
    return [t for t, c in res]

def between(lo, hi):
    """a simple fraction strictly between two decimals"""
    n = 1
    while True:
        n *= 2
        f = Fraction(int((lo + hi) / 2 * n), n)
        if lo < Decimal(f.numerator) / Decimal(f.denominator) < hi: return f

def heaviest(points, m, f):
    """largest weight in an open unit square whose tilt t has tan(t/2) = f, in exact integers"""
    p, q = f.numerator, f.denominator
    c, s, D = q * q - p * p, 2 * p * q, (q * q + p * p) * m
    R = sorted((c * x + s * y, -s * x + c * y, w) for x, y, w in points)
    U = [r[0] for r in R]
    best = 0
    for i in range(len(R)):
        if i and U[i] == U[i - 1]: continue
        strip = sorted((v, w) for u, v, w in R[i:bisect_left(U, U[i] + D)])   # points with u_i <= u < u_i + 1
        j = load = 0
        for v, w in strip:
            load += w
            while strip[j][0] <= v - D: load -= strip[j][1]; j += 1
            if load > best: best = load
    return best

def main(path):
    C = json.load(open(path))
    k, m, cap, n, pts = C["side"], C["grid"], C["cap"], C["squares_ruled_out"], [tuple(p) for p in C["points"]]
    assert all(isinstance(z, int) for p in pts for z in p) and all(w > 0 and 0 <= x <= k * m and 0 <= y <= k * m for x, y, w in pts)
    assert len({(x, y) for x, y, w in pts}) == len(pts)
    total = sum(w for x, y, w in pts)
    T = [Decimal(0)] + critical(pts, m) + [Decimal(1)]
    top = max(heaviest(pts, m, between(a, b)) for a, b in zip(T, T[1:]))
    ok = top <= cap and total > n * cap
    print(f"{path}: {len(pts)} points, {len(T) - 1} tilt ranges, heaviest open unit square {top} (allowed {cap}), total {total} = {total / cap:.4f} x {cap}")
    print(f"  {'PROVED' if ok else 'NOT PROVED'}: {n} unit squares cannot cover a square of side greater than {k}")
    return ok

if __name__ == "__main__":
    sys.exit(0 if all([main(p) for p in sys.argv[1:]]) else 1)
