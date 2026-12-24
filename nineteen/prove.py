#!/usr/bin/env python3
"""Runs the proof that 19 unit squares cannot cover a square of side greater than 4. See PROOF.md.

  python3 prove.py                 check everything (45 minutes on two processor cores)
  python3 prove.py --cases         only check that the cases cover all possibilities
  python3 prove.py 11 15           check these cases only
Options: -j THREADS, and --part to skip the test that the cases cover everything
"""
import itertools, json, math, os, subprocess, sys, time
from decimal import Decimal as Dec, getcontext
from fractions import Fraction
getcontext().prec = 80
HERE = os.path.dirname(os.path.abspath(__file__))
C = json.load(open(os.path.join(HERE, "cases.json")))
N, K = C["squares"], C["side"]                      # 19 and 4
SEG, LIN = C["segments_per_unit"], C["lines_per_unit"]
NC, CPU = C["cells"], C["cells_per_unit"]           # 44 x 44 cells of side 1/8 for the centre, for each tilt range
EDGES = [Fraction(p, C["tilt_edge_denominator"]) for p in C["tilt_edges"]]   # tan(tilt/2) at the ends of the tilt ranges
BINS = len(EDGES) - 1

def mask(name):
    """class as a table [tilt range][U cell][V cell]; checked to be unchanged by quarter turns"""
    bits = bin(int(C["classes"][name]["mask"], 16))[3:]
    assert len(bits) == BINS * NC * NC
    T = [[[bits[(t * NC + a) * NC + b] == "1" for b in range(NC)] for a in range(NC)] for t in range(BINS)]
    assert all(T[t][a][b] == T[t][NC - 1 - b][a] for t in range(BINS) for a in range(NC) for b in range(NC))
    return T

def check_cases():
    """every way to distribute 19 squares over the classes must fit one of the cases"""
    names = sorted({n for c in C["cases"] for n in c["limits"]})
    cuts = []
    for n in names:                                 # between these values nothing changes, so one value each is enough
        s = {0} | {lo for c in C["cases"] if n in c["limits"] for lo in [c["limits"][n][0]]} | {c["limits"][n][1] + 1 for c in C["cases"] if n in c["limits"]}
        cuts.append(sorted(v for v in s if v <= N))
    count = 0
    for v in itertools.product(*cuts):
        count += 1
        got = dict(zip(names, v))
        assert any(all(lo <= got[n] <= hi for n, (lo, hi) in c["limits"].items()) for c in C["cases"]), got
    print(f"cases: {len(C['cases'])} cases cover all {count} combinations of {len(names)} class counts")

def simplest(a, b):
    """fraction with the smallest denominator in [a,b]"""
    f = a.numerator // a.denominator
    if f == a: return Fraction(f)
    if f + 1 <= b: return Fraction(f + 1)
    return f + 1 / simplest(1 / (b - f), 1 / (a - f))

def small_tilts(m, tmax, piece):
    """[lo, hi, p, q]: ranges of tan(tilt/2) from 0 to at least tmax without a critical tilt inside, each with a sample p/q"""
    M = math.isqrt(2 * m * m) + 1
    top = tmax * 1.02
    found = []
    # critical: a cos + b sin = m for an integer vector (a,b) with m^2 <= a^2+b^2 < 2 m^2; tan(tilt/2) = (b -+ root)/(a+m)
    for a in range(-M, M + 1):
        for b in range(-M, M + 1):
            r = a * a + b * b
            if not m * m <= r < 2 * m * m: continue
            if a == -m:                             # the equation in tan(tilt/2) becomes linear
                if b and 0 < -a / b <= top: found.append((-a / b, a, b, 0))
                continue
            root = math.sqrt(r - m * m)
            for s in ((1, -1) if r > m * m else (1,)):
                t = (b - s * root) / (a + m)
                if 1e-9 < t <= top: found.append((t, a, b, s))
    found.sort()
    def exact(a, b, s):
        if a == -m: return Dec(m) / b
        return (b - s * Dec(a * a + b * b - m * m).sqrt()) / (a + m)
    T, i = [], 0
    while i < len(found):
        j = i
        while j + 1 < len(found) and found[j + 1][0] - found[j][0] < 1e-10: j += 1
        for v in sorted({exact(*f[1:]) for f in found[i:j + 1]}):
            # different numbers of this kind differ by far more than 1e-60 (PROOF.md, "Critical tilts")
            if not T or v - T[-1] > Dec(10) ** -60: T.append(v)
        i = j + 1
    out, lo = [], Dec(0)
    for hi in T:
        n = int((float(hi) - float(lo)) / piece) + 1
        for z in range(n):
            a, b = Fraction(lo + (hi - lo) * z / n), Fraction(lo + (hi - lo) * (z + 1) / n)
            w = (b - a) * (Fraction(3, 10) if n > 1 else Fraction(1, 50))
            f = simplest(a + w, b - w)
            assert a < f < b and f.denominator <= 16 * 10 ** 6
            out.append((float(a) * (1 - 1e-12), float(b) * (1 + 1e-12), f.numerator, f.denominator))
        lo = hi
        if hi >= tmax: break
    return out

_small = {}
def write_case(c, path):
    """puts the weights on the grid of spacing 1/m and writes the checker's input. Unit of weight: density unit / (2m)"""
    m, W = c["grid"], {}
    per, size = m // SEG, K * m
    assert per * SEG == m and m % LIN == 0
    for (line, i, j), d in zip(C["segments"], c["density"]):
        assert isinstance(d, int) and d >= 0
        if not d: continue
        images = {(o, l, x, y) for o in (0, 1) for l in (line, K * LIN - line) for x, y in ((i, j), (K * SEG - j, K * SEG - i))}
        for o, l, x, y in images:                   # density d on a segment: half of each small step goes to each of its ends
            for s in range(x * per, y * per):
                for e in (s, s + 1):
                    p = (l * (m // LIN), e) if o == 0 else (e, l * (m // LIN))
                    W[p] = W.get(p, 0) + d
    assert all(W[p] == W[(size - p[0], p[1])] == W[(p[1], p[0])] for p in W)       # all eight symmetries
    total, bonus = sum(W.values()), []
    for n, (lo, hi) in c["limits"].items():
        R = mask(n)
        if hi == 0: bonus.append((None, R)); continue
        if hi < N:
            w = c["penalty"][n + " at most"]; assert isinstance(w, int) and w >= 0
            total -= w * hi; bonus.append((-w, R))
        if lo > 0:                                  # at least lo in R means at most 19 - lo outside R
            w = c["penalty"][n + " at least"]; assert isinstance(w, int) and w >= 0
            total -= w * (N - lo); bonus.append((-w, [[[not z for z in col] for col in t] for t in R]))
    cap = (total - 1) // N
    assert total > N * cap and 20 * total < 2 ** 53
    bonus = [(-20 * cap if w is None else w, R) for w, R in bonus]
    key = (m, c["exact_up_to"])
    if key not in _small: _small[key] = small_tilts(m, c["exact_up_to"], 4e-4)
    with open(path, "w") as f:
        f.write(f"{m} {size}\n{BINS}\n" + " ".join(f"{e.numerator} {e.denominator}" for e in EDGES) + f"\n{CPU} {NC} {len(bonus)}\n")
        for w, R in bonus:
            f.write(f"{w}\n" + "".join("".join("1" if z else "0" for z in col) + "\n" for t in R for col in t))
        f.write(f"{len(W)}\n" + "".join(f"{x} {y} {w}\n" for (x, y), w in sorted(W.items())) + f"{cap}\n{len(_small[key])}\n")
        f.write("".join(f"{a!r} {b!r} {p} {q}\n" for a, b, p, q in _small[key]))
    return total, cap, len(W)

def main():
    args = sys.argv[1:]
    threads = os.cpu_count()
    if "-j" in args: i = args.index("-j"); threads = int(args[i + 1]); del args[i:i + 2]
    # tan(45 degrees / 2) = sqrt(2) - 1 must lie inside the last range, and the class tables must be symmetric
    assert EDGES[0] == 0 and (EDGES[-1] + 1) ** 2 > 2 and all(a < b for a, b in zip(EDGES, EDGES[1:])) and EDGES[1] > Fraction(12, 1000)
    if "--part" in args: args.remove("--part")
    else: check_cases()
    if "--cases" in args: return 0
    exe = os.path.join(HERE, "checker")
    if not os.path.exists(exe): subprocess.run(["g++", "-O3", "-march=native", "-fopenmp", "-o", exe, exe + ".cpp"], check=True)
    ok = True
    for c in C["cases"]:
        if args and str(c["name"]) not in args: continue
        t0, path = time.time(), os.path.join(HERE, f"case_{c['name']}.txt")
        total, cap, n = write_case(c, path)
        r = subprocess.run([exe, path, str(threads)], capture_output=True, text=True)
        good = r.returncode == 0 and f"VERIFIED: every open unit square catches at most {cap}." in r.stdout
        ok &= good
        print(f"case {c['name']}: {c['limits']}\n   {n} points, total {total} > 19 x {cap} (ratio {total / cap:.5f}): {'PROVED' if good else 'NOT PROVED'} in {time.time() - t0:.0f} s | " + r.stdout.strip().replace("\n", " | "), flush=True)
        os.remove(path)
    print("ALL CHECKED CASES PROVED" if ok else "SOMETHING IS NOT PROVED")
    return 0 if ok else 1

if __name__ == "__main__":
    sys.exit(main())
