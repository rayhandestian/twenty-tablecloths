"""Every k >= 3: k*k + k unit squares cover a square of side greater than k.

Combining. Let a square of side a+e be covered by A squares and one of side b+e by B squares.
Put the first at the lower left corner of [0, a+b+e]^2 and the second at the upper right, so it
occupies [a, a+b+e]^2. What is left is [0,a] x [a+e, a+b+e] and its mirror image, two a x b
rectangles covered by plain grids. In total A + B + 2ab squares. Writing A = a^2 + d(a), the
combined covering uses (a+b)^2 + d(a) + d(b).

The certificates for 12, 20 and 30 squares give d(3) <= 3, d(4) <= 4, d(5) <= 5, and every
k >= 3 is a sum of 3s, 4s and 5s, so d(k) <= k.

This script builds the combined covering for a range of k and hands it to the exact checker.
"""
import json, os, sys, time
from fractions import Fraction as F
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, ROOT)
import verify
def base(j):
    n = {3: 12, 4: 20, 5: 30}[j]
    c = json.load(open(os.path.join(ROOT, "certificates", f"square-square_{n:02d}.json")))
    return F(c["size"]), [tuple(map(F, p)) for p in c["pieces"]]
def parts(k):
    """k as a sum of 3s, 4s and 5s."""
    return [3] * (k // 3 - 1) + [3 + k % 3]
def cover(k):
    """Pieces covering a square of side greater than k, as (x, y, u), and that side."""
    js = parts(k); e = min(base(j)[0] - j for j in js)         # every block covers at least j+e
    out, at, starts = [], F(0), []
    for j in js:                                               # block j covers [at, at+j+e]^2
        mid = at + F(j + e) / 2
        out += [(x + mid, y + mid, u) for x, y, u in base(j)[1]]; starts.append((at, j)); at += j
    # grids: left of one block and above another, [p1, p1+a] x [p2+e, p2+b+e], and mirrored
    for q, (p2, b) in enumerate(starts):
        for p1, a in starts[:q]:
            out += [v for i in range(a) for m in range(b) for x, y in [(p1 + i + F(1, 2), p2 + e + m + F(1, 2))] for v in ((x, y, F(0)), (y, x, F(0)))]
    # Many of these squares only touch. Pulling all centres towards the middle by one factor f
    # covers f times the container with squares of side f, so unit squares cover it with room
    # to spare, which is what the exact checker asks for.
    c, f = F(k + e) / 2, 1 - e / (4 * k)
    return [((x - c) * f, (y - c) * f, u) for x, y, u in out], (k + e) * f
def certificate(k):
    pieces, side = cover(k)
    return {"shape": "square", "container": "square", "n": len(pieces), "size": str(side), "pieces": [[str(v) for v in p] for p in pieces]}
if __name__ == "__main__":
    lo, hi = (int(sys.argv[1]), int(sys.argv[2])) if len(sys.argv) > 2 else (3, 16)
    good = True
    for k in range(lo, hi + 1):
        t0 = time.time(); c = certificate(k); ok = verify.check(c) and F(c["size"]) > k and c["n"] == k * k + k
        good &= ok
        print(f"k={k:2d} = {'+'.join(map(str, parts(k)))}: {c['n']} squares cover side {float(F(c['size'])):.6f} > {k}  {'ok' if ok else 'FAIL'}  ({time.time() - t0:.1f}s)")
    sys.exit(not good)
