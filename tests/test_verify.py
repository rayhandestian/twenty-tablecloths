"""The exact checker must accept true coverings and reject every damaged one."""
import copy, json, math, os, random, sys
from fractions import Fraction as F
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path[:0] = [ROOT, os.path.join(ROOT, "tools")]
import verify

def grid(k, eps):
    """k x k unit squares pulled together slightly: covers just under k."""
    c = [[str((F(2 * i - k + 1, 2)) * (1 - eps)), str((F(2 * j - k + 1, 2)) * (1 - eps)), "0"] for i in range(k) for j in range(k)]
    return {"shape": "square", "container": "square", "n": k * k, "size": str(k * (1 - 2 * eps)), "pieces": c}

def covered(cert, x, y):
    """Plain floating point membership test, written separately from verify.py."""
    m = 4 if cert["shape"] == "square" else 3
    h = 0.5 / math.tan(math.pi / m)
    for px, py, u in cert["pieces"]:
        t = 2 * math.atan(float(F(u))); dx, dy = x - float(F(px)), y - float(F(py))
        if all(math.cos(t + 2 * math.pi * k / m) * dx + math.sin(t + 2 * math.pi * k / m) * dy <= h + 1e-12 for k in range(m)): return True
    return False

def sample(cert, rng):
    s = float(F(cert["size"])); c = cert["container"]
    while True:
        if c == "circle":
            x, y = rng.uniform(-s, s), rng.uniform(-s, s)
            if x * x + y * y <= s * s: return x, y
        elif c == "square": return rng.uniform(-s / 2, s / 2), rng.uniform(-s / 2, s / 2)
        else:
            x, y = rng.uniform(-s / 2, s / 2), rng.uniform(0, s * 3 ** .5 / 2)
            if y <= 3 ** .5 * (s / 2 - abs(x)): return x, y - s * 3 ** .5 / 6

def main():
    rng = random.Random(1); fails = 0
    def expect(name, cert, want):
        nonlocal fails
        got = verify.check(cert)
        if got != want: fails += 1; print("WRONG:", name, "returned", got)
    e = F(1, 10 ** 6)
    for k in (1, 2, 3):
        g = grid(k, e)
        if k > 1: expect(f"grid {k}", g, True)
        big = copy.deepcopy(g); big["size"] = str(F(g["size"]) + 3 * k * e); expect(f"grid {k} too large", big, False)
        for i in range(k * k):
            if k == 1: break
            d = copy.deepcopy(g); del d["pieces"][i]; d["n"] -= 1; expect(f"grid {k} without {i}", d, False)
    paths = sys.argv[1:] or [os.path.join(ROOT, "certificates", f) for f in sorted(os.listdir(os.path.join(ROOT, "certificates"))) if f.endswith(".json")]
    tried = 0
    for p in paths:
        c = json.load(open(p)); name = os.path.basename(p)
        expect(name, c, True)
        for _ in range(4000):
            x, y = sample(c, rng)
            if not covered(c, x, y): fails += 1; print("UNCOVERED POINT in", name, x, y); break
        # a size just above the local optimum cannot pass
        d = copy.deepcopy(c); d["size"] = str(F(c["size"]) * (1 + F(1, 10 ** 7))); expect(name + " larger", d, False); tried += 1
        for i in rng.sample(range(c["n"]), min(4, c["n"])):
            d = copy.deepcopy(c); del d["pieces"][i]; d["n"] -= 1
            # losing a piece matters unless the others happen to cover its place
            lost = any(not covered(d, *sample(d, rng)) for _ in range(6000))
            if lost: expect(f"{name} without piece {i}", d, False); tried += 1
    print(f"{len(paths)} certificates, {tried} damaged copies, {fails} wrong answers")
    return 1 if fails else 0
if __name__ == "__main__": sys.exit(main())
