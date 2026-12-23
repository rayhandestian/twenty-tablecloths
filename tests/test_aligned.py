"""Uncovered area on nearly aligned layouts, checked against exact rational arithmetic."""
import ctypes, math, random, sys
from fractions import Fraction as F
lib = ctypes.CDLL(__import__("os").path.abspath(sys.argv[1] if len(sys.argv) > 1 else "build/libcover.so"))
lib.cover_eval.restype = ctypes.c_double

def fast(M, kind, size, conf):
    n = len(conf); x = (ctypes.c_double * (3 * n))(*[v for c in conf for v in c]); g = (ctypes.c_double * (3 * n))()
    return lib.cover_eval(M, kind, n, ctypes.c_double(size), x, g)

def poly(M, cx, cy, th, side=1.0):
    R = side / (2 * math.sin(math.pi / M))
    return [(F(cx + R * math.cos(th + (2 * k + 1) * math.pi / M)), F(cy + R * math.sin(th + (2 * k + 1) * math.pi / M))) for k in range(M)]

def exact(K, polys):
    segs = [(p[i], p[(i + 1) % len(p)]) for p in [K] + polys for i in range(len(p))]
    xs = {v[0] for p in [K] + polys for v in p}
    for i in range(len(segs)):
        (a, b), (c, d) = segs[i], (None, None)
        for j in range(i):
            c, d = segs[j]
            r = (b[0] - a[0], b[1] - a[1]); s = (d[0] - c[0], d[1] - c[1])
            det = r[0] * s[1] - r[1] * s[0]
            if det:
                t = ((c[0] - a[0]) * s[1] - (c[1] - a[1]) * s[0]) / det
                u = ((c[0] - a[0]) * r[1] - (c[1] - a[1]) * r[0]) / det
                if 0 <= t <= 1 and 0 <= u <= 1: xs.add(a[0] + t * r[0])
    lo, hi = min(v[0] for v in K), max(v[0] for v in K)
    xs = sorted(x for x in xs if lo <= x <= hi)
    def span(p, x):
        ys = []
        for i in range(len(p)):
            a, b = p[i], p[(i + 1) % len(p)]
            if min(a[0], b[0]) <= x <= max(a[0], b[0]) and a[0] != b[0]:
                ys.append(a[1] + (b[1] - a[1]) * (x - a[0]) / (b[0] - a[0]))
        return (min(ys), max(ys)) if ys else None
    tot = F(0)
    for x0, x1 in zip(xs, xs[1:]):
        if x0 == x1: continue
        m = (x0 + x1) / 2
        k = span(K, m)
        cur, free = k[0], F(0)
        for a, b in sorted(s for s in (span(p, m) for p in polys) if s):
            if a >= k[1]: break
            if a > cur: free += a - cur
            cur = max(cur, b)
        if cur < k[1]: free += k[1] - cur
        tot += free * (x1 - x0)
    return float(tot)

rng = random.Random(7); worst = 0; count = 0; neg = 0
for rep in range(260):
    mag = rng.choice([0, 1e-16, 3e-16, 1e-15, 1e-14, 1e-13, 1e-12, 1e-10, 1e-8, 1e-5, 1e-3])
    if rep % 2 == 0:
        M, kind = 4, 4; size = rng.choice([2.0, 2.0 + 1e-9, 2.05, 1.9])
        conf = [[(i - .5) * size / 2 * rng.choice([1, 1, .98]), (j - .5) * size / 2, rng.choice([0, math.pi / 2, math.pi])] for i in (0, 1) for j in (0, 1)]
        conf += [[rng.choice([0, .5, -.5, rng.uniform(-1, 1)]), rng.choice([0, .5, -.5]), rng.choice([0, 0, math.pi / 4, rng.uniform(0, 1.5)])] for _ in range(rng.randint(0, 3))]
        K = [(F(-size / 2), F(-size / 2)), (F(size / 2), F(-size / 2)), (F(size / 2), F(size / 2)), (F(-size / 2), F(size / 2))]
    else:
        M, kind = 3, 3; size = rng.choice([2.0, 2.02, 1.95]); h = math.sqrt(3) / 6
        base = -size * h
        up = math.pi / 6 + math.pi * 0  # normals at up, up+120, up+240; bottom normal is -90 deg
        conf = [[-size / 2 + .5, base + h, up], [size / 2 - .5, base + h, up], [0, 2 * size * h - 2 * h, up], [0, base + 2 * h, up + math.pi]]
        conf += [[rng.choice([0, .5, -.5]), base + h, rng.choice([up, up + math.pi])] for _ in range(rng.randint(0, 3))]
        R = size / math.sqrt(3)
        K = [(F(-size / 2), F(base)), (F(size / 2), F(base)), (F(0), F(2 * size * h))]
    conf = [[v + mag * rng.uniform(-1, 1) for v in c] for c in conf]
    e = exact(K, [poly(M, *c) for c in conf]); f = fast(M, kind, size, conf)
    worst = max(worst, abs(e - f)); neg = min(neg, f); count += 1
    if abs(e - f) > 1e-10: print("MISMATCH", M, size, mag, e, f)
print(f"{count} aligned layouts: worst area error {worst:.1e}, most negative value {neg:.1e}")
sys.exit(worst > 1e-10)
