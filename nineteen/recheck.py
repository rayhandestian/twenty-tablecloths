#!/usr/bin/env python3
"""A second, separately written check of the proof that 19 unit squares cannot cover a square of
side greater than 4 (PROOF.md). It reads the same data, cases.json, and shares no code with
prove.py and checker.cpp.

  recheck.py [-j THREADS]           all 18 cases, about 10 minutes on two processor cores
  recheck.py [-j THREADS] 2 11      only these cases
  recheck.py simple                 only the two short proofs in simple/, a second or two
"""
import json, math, os, subprocess, sys, tempfile, time
from fractions import Fraction as F
HERE = os.path.dirname(os.path.abspath(__file__))
ONE = 10 ** 70                                              # critical tilts are kept as whole multiples of 1e-70

def cover_all(cases, squares):
    """Statement (A). Split the possible counts of one class after the other at the limits of the
    cases that are still open, and stop as soon as some case has no open condition left."""
    leaves = 0
    def go(box, open_cases):
        nonlocal leaves
        for c in open_cases:
            if all(lo <= box[n][0] and box[n][1] <= hi for n, (lo, hi) in c["limits"].items()): leaves += 1; return
        for c in open_cases:
            for n, (lo, hi) in c["limits"].items():
                a, b = box[n]
                for cut in (lo, hi + 1):                    # a <= count < cut, or cut <= count <= b
                    if a < cut <= b:
                        for part in ((a, cut - 1), (cut, b)):
                            new = dict(box); new[n] = part
                            go(new, [z for z in open_cases if all(l <= new[k][1] and new[k][0] <= h for k, (l, h) in z["limits"].items())])
                        return
        raise SystemExit(f"NOT PROVED: no case applies to {box}")
    go({n: (0, squares) for c in cases for n in c["limits"]}, cases)
    return leaves

def table(C, name):
    """The class as rows [tilt range][a][b], and a check that quarter turns (U,V) -> (-V,U) keep it."""
    n, r = C["cells"], len(C["tilt_edges"]) - 1
    bits = int(C["classes"][name]["mask"], 16); size = r * n * n
    assert bits >> size == 1                                # a leading 1 marks the length
    at = lambda t, a, b: bits >> (size - 1 - ((t * n + a) * n + b)) & 1
    T = [[[at(t, a, b) for b in range(n)] for a in range(n)] for t in range(r)]
    # the cell [a, a+1) x [b, b+1), counted from -n/2, goes to [n-1-b, n-b) x [a, a+1)
    assert all(T[t][n - 1 - b][a] == T[t][a][b] for t in range(r) for a in range(n) for b in range(n))
    return T

def points(C, case):
    """{(x, y): weight} in units of 1/(2m) from the middle: each segment of the list and its images
    under the eight symmetries once, with its density d on every step of length 1/m, half at each end."""
    m, k = case["grid"], C["side"]
    lines, parts = F(2 * m, C["lines_per_unit"]), F(2 * m, C["segments_per_unit"])
    assert lines.denominator == parts.denominator == 1 and parts.numerator % 2 == 0
    assert len(case["density"]) == len(C["segments"])
    W = {}
    for (l, i, j), d in zip(C["segments"], case["density"]):
        assert type(d) is int and d >= 0 and 0 <= i < j <= k * C["segments_per_unit"] and 0 <= l <= k * C["lines_per_unit"]
        c, a, b = int(l * lines) - k * m, int(i * parts) - k * m, int(j * parts) - k * m
        ends = set()
        for x0, y0, x1, y1 in ((c, a, c, b), (a, c, b, c)):
            for sx in (1, -1):
                for sy in (1, -1): ends.add(tuple(sorted(((sx * x0, sy * y0), (sx * x1, sy * y1)))))
        for (x0, y0), (x1, y1) in ends:
            dx, dy = 2 * (x1 > x0), 2 * (y1 > y0); n = max(x1 - x0, y1 - y0) // 2
            for z in range(n):
                for e in (z, z + 1):
                    p = (x0 + e * dx, y0 + e * dy); W[p] = W.get(p, 0) + d
    assert all(max(abs(x), abs(y)) <= k * m and W.get((-x, y)) == w and W.get((y, x)) == w for (x, y), w in W.items())
    return {p: w for p, w in W.items() if w}

def simplest(a, b):
    """The fraction with the smallest denominator strictly between a < b."""
    n = a.numerator // a.denominator
    if n + 1 < b: return F(n + 1)
    a, b = a - n, b - n                                     # now 0 <= a < b <= 1
    if a == 0: return n + F(1, b.denominator // b.numerator + 1)
    return n + 1 / simplest(1 / b, 1 / a)

def exact_ranges(m, upto, longest=2e-4):
    """The ranges of T = tan(tilt/2) between neighbouring critical tilts, from 0 to past `upto`, each
    with a sample. Critical: a cos + b sin = m for whole a, b with m^2 <= a^2 + b^2 < 2 m^2. In T this
    reads (a + m) T^2 - 2 b T + (m - a) = 0."""
    end, big = upto * 1.05, math.isqrt(2 * m * m) + 1
    slack = 2 * end * big + 2                               # |b sin| is below this, so |a - m| is too
    found = set()
    for a in range(max(-big, math.floor(m - slack)), min(big, math.ceil(m * (1 + 2 * end * end) + slack)) + 1):
        for b in range(-big, big + 1):
            R = a * a + b * b - m * m
            if R < 0 or R >= m * m: continue
            root = math.isqrt(R * ONE * ONE)                # floor of sqrt(R) in units of 1/ONE
            for s in (-1, 1):
                t = (b * ONE + s * root) // (a + m)         # off by less than 2
                if ONE // 10 ** 12 < t < int(end * 10 ** 15) * (ONE // 10 ** 15): found.add(t)
    T = []
    for t in sorted(found):
        # Different critical values differ by more than (3m)^-14 > 1e-49 for m <= 960 (PROOF.md), so what
        # is closer than 1e-62 is one value with rounding.
        if T and t - T[-1] < 10 ** 8: continue
        assert not T or t - T[-1] > ONE // 10 ** 50
        T.append(t)
    out, lo = [], 0
    for hi in T:
        pieces = int((hi - lo) / ONE / longest) + 1
        for z in range(pieces):
            a, b = F(lo + (hi - lo) * z // pieces + 4, ONE), F(lo + (hi - lo) * (z + 1) // pieces - 4, ONE)
            w = (b - a) / 20; s = simplest(a + w, b - w)
            assert a < s < b and s.denominator < 1.6e7
            out.append((max(0.0, float(a) - 1e-15), float(b) + 1e-15, s.numerator, s.denominator))
        lo = hi
        if hi > upto * ONE: break
    assert lo > upto * ONE
    return out, float(F(lo, ONE)) - 1e-14                   # the other method starts just before the last range ends

def sweep(m, cells, per, edges, terms, W, cap, X, start, threads):
    """Hand one weighting to recheck.cpp and return what it says."""
    exe = os.path.join(HERE, "recheck"); src = exe + ".cpp"
    if not os.path.exists(exe) or os.path.getmtime(exe) < os.path.getmtime(src):
        subprocess.run(["g++", "-O3", "-march=native", "-std=c++17", "-pthread", "-o", exe, src], check=True)
    with tempfile.NamedTemporaryFile("w", suffix=".txt", delete=False) as f:
        f.write(f"{2 * m} {cells} {per} {len(edges) - 1}\n" + " ".join(map(repr, edges)) + f"\n{len(terms)}\n")
        for l, T in terms: f.write(f"{l}\n" + "\n".join("".join(map(str, r)) for t in T for r in t) + "\n")
        f.write(f"{len(W)}\n" + "".join(f"{x} {y} {w}\n" for (x, y), w in W.items()) + f"{cap}\n{len(X)} {start!r} {STEP!r}\n")
        f.write("".join(f"{lo!r} {hi!r} {p} {q}\n" for lo, hi, p, q in X))
    r = subprocess.run([exe, f.name, threads], capture_output=True, text=True); os.remove(f.name)
    return r.returncode == 0 and r.stdout.startswith("PROVED:"), r.stdout.strip()

EXACT, STEP = 0.0025, 1.2e-3                                # exact ranges up to T = EXACT, then steps of relative size STEP
def simple(threads):
    """One weighting and no cases: 11 squares for side 3 and 18 for side 4."""
    good = True
    for name in ("weights_side3.json", "weights_side4.json"):
        C = json.load(open(os.path.join(HERE, "simple", name))); k, m, n, cap = C["side"], C["grid"], C["squares_ruled_out"], C["cap"]
        W = {(2 * x - k * m, 2 * y - k * m): w for x, y, w in C["points"]}
        assert len(W) == len(C["points"]) and all(type(w) is int and w > 0 and max(abs(x), abs(y)) <= k * m and W.get((-x, y)) == w and W.get((y, x)) == w for (x, y), w in W.items())
        X, start = exact_ranges(m, 0.4143, longest=1)       # beyond tan(45 degrees / 2), so nothing is left for the other method
        ok, text = sweep(m, 0, 1, [0.0, 0.4143], [], W, cap, X, start, threads); ok = ok and sum(W.values()) > n * cap; good &= ok
        print(f"side {k}: {len(W)} points, total {sum(W.values())} > {n} x {cap}. {text}\n   {'so' if ok else 'NOT PROVED that'} {n} unit squares cannot cover a square of side greater than {k}", flush=True)
    return good

def main():
    a = sys.argv[1:]; threads = str(os.cpu_count())
    if "-j" in a: i = a.index("-j"); threads = a[i + 1]; del a[i:i + 2]
    if a == ["simple"]: return not simple(threads)
    C = json.load(open(os.path.join(HERE, "cases.json"))); n = C["squares"]
    edges, den = C["tilt_edges"], C["tilt_edge_denominator"]
    assert edges[0] == 0 and all(x < y for x, y in zip(edges, edges[1:])) and math.log2(den) % 1 == 0 and max(edges) < 2 ** 50
    assert (edges[-1] + den) ** 2 > 2 * den * den           # tan(45 degrees / 2) = sqrt(2) - 1 is inside
    print(f"(A) the {len(C['cases'])} cases leave nothing out ({cover_all(C['cases'], n)} boxes of counts)", flush=True)
    tables, ranges, good = {}, {}, True
    for case in C["cases"]:
        if a and str(case["name"]) not in a: continue
        t0, W, terms = time.time(), points(C, case), []
        total = sum(W.values())
        for name, (lo, hi) in case["limits"].items():
            T = tables.setdefault(name, table(C, name))
            if hi == 0: terms.append((total, T)); continue  # such squares do not occur; this makes their score at most 0
            if hi < n: l = case["penalty"][name + " at most"]; terms.append((l, T)); total -= l * hi
            if lo > 0:                                      # at least lo inside means at most n - lo outside
                l = case["penalty"][name + " at least"]; total -= l * (n - lo)
                terms.append((l, [[[1 - z for z in r] for r in t] for t in T]))
            assert type(l) is int and l >= 0
        cap = (total - 1) // n; assert n * cap < total and sum(W.values()) < 2 ** 60
        m = case["grid"]
        if m not in ranges: ranges[m] = exact_ranges(m, EXACT)
        X, start = ranges[m]
        ok, text = sweep(m, C["cells"], C["cells_per_unit"], [e / den for e in edges], terms, W, cap, X, start, threads); good &= ok
        print(f"(B) case {case['name']}: {len(W)} points, total {total} > {n} x {cap}. {text} ({time.time() - t0:.0f} s)", flush=True)
    print("EVERY CHECKED CASE IS IMPOSSIBLE" if good else "SOMETHING IS NOT PROVED"); return not good
if __name__ == "__main__": sys.exit(main())
