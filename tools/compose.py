"""Every k >= 3: k*k + k unit squares cover a square of side greater than k. Built and checked exactly.

  compose.py <from> <to>          coverings set corner to corner along the diagonal
  compose.py corner <to>          the step from k to k + 1, starting from 12 squares alone

The corner step. If N unit squares cover a square of side k + a, with 0 < a <= 1, then N + 2k + 2
cover one of side k + 1 + e for e = (sqrt(1 + a^2) - 1) / (1 + a), which is greater than 0.

  Put the old covering in the lower left corner. Lay k straight squares along the top, starting
  at the left side, and k along the right, starting at the bottom. What is left is in the upper
  right corner, a square of side 1 + e. In coordinates that start at its lower left corner, the
  old covering reaches [0, a]^2. One straight square covers [0, 1] x [e, 1 + e]. The rest lies in
  the hull of (a, 0), (1 + e, 0), (1 + e, 1 + e), (1, 1 + e), (a, e). Measured along the sides of
  a square turned by the angle t with tan t = a, that hull is (1 + e) sin t + (1 + e - a) cos t = 1
  wide and (1 + e) cos t + e sin t = 1 high, so one unit square covers it.

  Starting from 12 squares for k = 3 this gives k*k + k, because k*k + k + 2k + 2 = (k+1)^2 + (k+1).
  The room left over shrinks quickly: 0.00012 for k = 4, 0.000000007 for k = 5.

Corner to corner. Let a square of side a+e be covered by A squares and one of side b+e by B
squares. Put the first at the lower left corner of [0, a+b+e]^2 and the second at the upper right,
so it occupies [a, a+b+e]^2. What is left is [0,a] x [a+e, a+b+e] and its mirror image, two a x b
rectangles covered by plain grids. In total A + B + 2ab squares. Writing A = a^2 + d(a), the
combined covering uses (a+b)^2 + d(a) + d(b).

  The certificates for 12, 20 and 30 squares give d(3) <= 3, d(4) <= 4, d(5) <= 5, and every
  k >= 3 is a sum of 3s, 4s and 5s, so d(k) <= k again, now with room of 0.0025 or more.
"""
import json, math, os, sys, time
from fractions import Fraction as F
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, ROOT)
import verify
HALF = F(1, 2)
def base(j):
    n = {3: 12, 4: 20, 5: 30}[j]
    c = json.load(open(os.path.join(ROOT, "certificates", f"square-square_{n:02d}.json")))
    return F(c["size"]), [tuple(map(F, p)) for p in c["pieces"]]
def certificate(pieces, side, f):
    """Many of the squares only touch. Pulling all centres towards the middle by one factor f
    covers f times the container with squares of side f, so unit squares cover it with room to
    spare, which is what the exact checker asks for. Pieces are centred on the container."""
    return {"shape": "square", "container": "square", "n": len(pieces), "size": str(side * f), "pieces": [[str(x * f), str(y * f), str(u)] for x, y, u in pieces]}

def corner_step(pieces, k, side, digits):
    """N pieces on a square of side k + a -> N + 2k + 2 pieces on one of side k + 1 + e."""
    a = side - k; assert 0 < a <= 1
    # u = tan(t/2) as a fraction with tan t at most a, and as close to it as `digits` allow
    tan = F(math.floor(a * 10 ** digits), 10 ** digits); q = 10 ** (2 * digits + 6); r = 1 + tan * tan
    u = (F(math.isqrt(r.numerator * q * q // r.denominator), q) - 1) / tan
    c, s = (1 - u * u) / (1 + u * u), 2 * u / (1 + u * u); assert u > 0 and s <= a * c
    e = (1 - c) / (c + s); new = k + 1 + e; o = -new / 2                         # o: the lower left corner
    out = [(x + o + side / 2, y + o + side / 2, v) for x, y, v in pieces]
    for i in range(k): out += [(o + i + HALF, o + k + e + HALF, F(0)), (o + k + e + HALF, o + i + HALF, F(0))]
    out.append((o + k + HALF, o + k + e + HALF, F(0)))                            # the straight one in the corner
    # the turned one, centred on what is left, measured along its own sides from the lower right corner of the gap
    wide, high = ((1 + e) * s - (1 + e - a) * c) / 2, ((1 + e) * c + e * s) / 2
    assert (1 + e) * s + (1 + e - a) * c <= 1 and 2 * high <= 1
    out.append((o + new + wide * c - high * s, o + k + wide * s + high * c, u))
    return out, new

def parts(k):
    """k as a sum of 3s, 4s and 5s."""
    return [3] * (k // 3 - 1) + [3 + k % 3]
def diagonal(k):
    """Pieces covering a square of side greater than k, as (x, y, u) from its centre, and that side."""
    js = parts(k); e = min(base(j)[0] - j for j in js)         # every block covers at least j+e
    out, at, starts = [], F(0), []
    for j in js:                                               # block j covers [at, at+j+e]^2
        mid = at + F(j + e) / 2
        out += [(x + mid, y + mid, u) for x, y, u in base(j)[1]]; starts.append((at, j)); at += j
    # grids: left of one block and above another, [p1, p1+a] x [p2+e, p2+b+e], and mirrored
    for q, (p2, b) in enumerate(starts):
        for p1, a in starts[:q]:
            out += [v for i in range(a) for m in range(b) for x, y in [(p1 + i + HALF, p2 + e + m + HALF)] for v in ((x, y, F(0)), (y, x, F(0)))]
    c = F(k + e) / 2
    return [(x - c, y - c, u) for x, y, u in out], k + e

def report(k, how, pieces, side):
    t0 = time.time(); room = side - k; c = certificate(pieces, side, 1 - room / (4 * k))
    ok = F(c["size"]) > k and c["n"] == k * k + k and verify.check(c)
    print(f"k={k:2d} = {how}: {c['n']} squares cover a square of side {k} + {float(F(c['size']) - k):.3g}  {'ok' if ok else 'FAIL'}  ({time.time() - t0:.1f}s)", flush=True)
    return ok
if __name__ == "__main__":
    good = True
    if sys.argv[1:2] == ["corner"]:
        side, pieces = base(3); digits = 12
        for k in range(4, int(sys.argv[2] if len(sys.argv) > 2 else 8) + 1):
            pieces, side = corner_step(pieces, k - 1, side, digits); digits = 2 * digits + 4
            good &= report(k, f"{k - 1} and a corner", pieces, side)
    else:
        lo, hi = (int(sys.argv[1]), int(sys.argv[2])) if len(sys.argv) > 2 else (3, 16)
        for k in range(lo, hi + 1): good &= report(k, "+".join(map(str, parts(k))), *diagonal(k))
    sys.exit(not good)
