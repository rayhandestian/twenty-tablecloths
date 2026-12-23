"""Look for coverings cheaper than k*k + k and record how close they get (data/limits.json).

  limits.py <seconds per case>

Three kinds of evidence, none of them a proof:
  squares     k*k + k - 1 squares on a square of side k. The plain grid always reaches k; here
              every layout in which some line across lies under k straight squares is ruled out,
              since those can never pass k. Listed: the best size among the remaining layouts.
  rectangles  a x b tables with fewer than (a+b)/2 extra squares. Listed: the best scale
              factor f, meaning a table of f*a by f*b. Anything above 1 would improve k*k + k.
  seams       an endless diagonal band of width w between two staircases, repeating every p
              steps, with q extra squares per period. Listed: the largest shift found.
"""
import json, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sec = int(sys.argv[1]) if len(sys.argv) > 1 else 120
def best(out): return float(re.search(r"best=([0-9.]+)", out).group(1))
def square(k, sym):
    n = k * k + k - 1; p = subprocess.run([f"{ROOT}/build/evolve", "4", "4", str(n), str(float(k)), str(sec), str(n), os.devnull, "9", sym], capture_output=True, text=True, env={**os.environ, "OPENSIDES": "1"})
    return {"k": k, "squares": n, "symmetry": sym, "best_side": best(p.stdout)}
def rectangle(a, b, sym):
    extra = -(-(a + b) // 2) - 1; n = a * b + extra; r = {"a": a, "b": b, "squares": n, "extra": extra, "half_sum": (a + b) / 2, "symmetry": sym}
    for key, env in (("best_factor", {}), ("best_factor_beyond_grid", {"OPENSIDES": "1"})):
        p = subprocess.run([f"{ROOT}/build/evolve", "4", "2", str(n), "1.0", str(sec // 2), str(n), os.devnull, "9", sym], capture_output=True, text=True, env={**os.environ, "RECT": f"{a}x{b}", **env}); r[key] = best(p.stdout)
    return r
def seam(p, w, q):
    o = subprocess.run([f"{ROOT}/build/seam", str(p), str(w), str(q), str(sec), "5"], capture_output=True, text=True).stdout
    return {"period": p, "width": w, "extra": q, "largest_shift": float(re.search(r"largest shift (-?[0-9.]+)", o).group(1))}
jobs = [(square, a) for a in ((3, "none"), (4, "none"), (5, "c2"), (6, "c2"))]
jobs += [(rectangle, a) for a in ((1, 2, "none"), (1, 3, "none"), (1, 4, "none"), (2, 3, "none"), (2, 4, "none"), (2, 5, "none"), (3, 4, "none"), (4, 5, "c2"), (3, 8, "c2"), (4, 7, "c2"), (5, 6, "c2"), (4, 9, "c2"), (5, 8, "c2"))]
jobs += [(seam, a) for a in ((1, 1, 1), (2, 2, 2), (3, 2, 3), (2, 2, 1), (2, 3, 1), (2, 4, 1), (3, 3, 2), (3, 4, 2), (4, 3, 3))]
with ThreadPoolExecutor(int(os.environ.get("THREADS", "2"))) as ex: res = list(ex.map(lambda j: (j[0].__name__, j[0](*j[1])), jobs))
out = {"seconds_per_case": sec, "squares": [r for k, r in res if k == "square"], "rectangles": [r for k, r in res if k == "rectangle"], "seams": [r for k, r in res if k == "seam"]}
json.dump(out, open(f"{ROOT}/data/limits.json", "w"), indent=1)
for k in ("squares", "rectangles", "seams"):
    print(k); [print("  ", r) for r in out[k]]
