"""Combine two coverings of squares into one of side s(a) + s(b), using 2a + 2b squares.

Copies of the a-covering go in two opposite corners and copies of the b-covering in the other
two (needs s(a) >= s(b)). The second copy of each is turned by half a turn, so the result has a
half-turn symmetry. With an extra argument, that many squares are added at random places.
"""
import math, os, random, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, os.path.join(ROOT, "tools"))
from certify import best_line
def cover(n):
    k = math.isqrt(n)
    if k * k == n: return float(k), [v for i in range(k) for j in range(k) for v in (i - (k - 1) / 2, j - (k - 1) / 2, 0.0)]
    return best_line(f"{ROOT}/runs/square-square_{n}.txt")
def combine(a, b):
    (sa, xa), (sb, xb) = cover(a), cover(b)
    if sa < sb: (sa, xa), (sb, xb) = (sb, xb), (sa, xa)
    S = sa + sb; out = []
    for s, x, mx, my in ((sa, xa, sa / 2, sa / 2), (sb, xb, sb / 2, sa + sb / 2)):
        for i in range(0, len(x), 3):
            u, v = x[i] + mx - S / 2, x[i + 1] + my - S / 2
            out += [(u, v, x[i + 2]), (-u, -v, x[i + 2] + math.pi)]
    return S, out
if __name__ == "__main__":
    a, b = int(sys.argv[1]), int(sys.argv[2]); extra = int(sys.argv[3]) if len(sys.argv) > 3 else 0
    S, p = combine(a, b); n = len(p) + extra
    with open(f"{ROOT}/runs/square-square_{n}.txt", "a") as f:
        for rep in range(1 if not extra else 12):
            q = p + [(random.uniform(-S / 2, S / 2), random.uniform(-S / 2, S / 2), random.uniform(0, 1.57)) for _ in range(extra)]
            f.write(f"4 4 {n} {S:.15f} " + " ".join(repr(v) for t in q for v in t) + "\n")
    print(f"{n} squares: side {S:.9f}, area {S * S:.6f}")
