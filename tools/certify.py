"""Turn the best covering of a run file into a rational certificate and check it.

The optimum itself has edges that touch exactly, so the certificate claims a size smaller by
one part in a billion and pulls the pieces together by the same factor. That leaves a small
overlap everywhere, enough to survive rounding to fractions.
"""
import json, math, os, sys
from fractions import Fraction as F
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, ROOT)
import verify
NAMES = {"square-square": ("square", "square"), "square-triangle": ("square", "triangle"), "square-circle": ("square", "circle"),
         "tri-square": ("triangle", "square"), "tri-triangle": ("triangle", "triangle"), "tri-circle": ("triangle", "circle")}
def best_line(path):
    best = None
    for l in open(path):
        f = l.split()
        if len(f) > 4 and len(f) == 4 + 3 * int(f[2]) and (best is None or float(f[3]) > best[0]): best = (float(f[3]), list(map(float, f[4:])))
    return best
def certificate(table, n, s, x, shrink=1e-9, bits=46):
    shape, cont = NAMES[table]; m = 4 if shape == "square" else 3
    r = lambda v: F(round(v * 2 ** bits), 2 ** bits)
    pieces = []
    for i in range(n):
        cx, cy, th = x[3 * i:3 * i + 3]
        th = math.remainder(th, 2 * math.pi / m)          # smallest equivalent rotation
        pieces.append([str(r(cx * (1 - shrink))), str(r(cy * (1 - shrink))), str(r(math.tan(th / 2)))])
    digits = 10 ** 9
    size = F(math.floor(s * (1 - shrink) * digits - 0.05), digits)
    return {"shape": shape, "container": cont, "n": n, "size": str(size), "pieces": pieces}
def make(table, n, save=None):
    s, x = best_line(f"{ROOT}/runs/{table}_{n}.txt")
    for shrink in (1e-9, 3e-9, 1e-8, 1e-7):
        c = certificate(table, n, s, x, shrink)
        if verify.check(c):
            if save: json.dump(c, open(save, "w"), separators=(",", ":"))
            return s, c, shrink
    return s, None, None
if __name__ == "__main__":
    # certify.py                 certify every listed entry: records in certificates/, the rest in certificates/known/
    # certify.py table:n ...     certify these and print the outcome
    if len(sys.argv) > 1:
        for a in sys.argv[1:]:
            t, n = a.rsplit(":", 1); s, c, sh = make(t, int(n))
            print(f"{t} n={n}: solver {s:.12f}  " + (f"certified {float(F(c['size'])):.9f} (shrink {sh})" if c else "NOT certified"))
        sys.exit()
    PUB = json.load(open(f"{ROOT}/data/published.json")); os.makedirs(f"{ROOT}/certificates/known", exist_ok=True)
    total = failed = new = 0
    for t in NAMES:
        for n, r in PUB[t]["records"].items():
            p = f"{ROOT}/runs/{t}_{n}.txt"
            if not os.path.exists(p): continue
            s, _ = best_line(p); better = s > r["value"] + r["slack"] + 2e-8; name = f"{t}_{int(n):02d}.json"
            own = better or (t, n) == ("square-square", "12")   # 12 squares: a building block for every k
            s, c, sh = make(t, int(n), f"{ROOT}/certificates/{'' if own else 'known/'}{name}"); total += 1; new += better
            if c is None: failed += 1; print(f"{t} n={n}: NOT certified at {s:.12f}")
            elif own: print(f"{t} n={n}: listed {r['value']:.6f}, certified {float(F(c['size'])):.9f}")
    print(f"{total} coverings, {new} larger than listed, {failed} not certified")
