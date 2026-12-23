"""Find the exact size of a locally optimal covering.

  exact_value.py table:n [digits] [max degree]      (needs `make`, numpy, scipy, mpmath, python-flint)

At a local optimum the critical gaps are closed: three edge lines meet in a point (or two on the
container's boundary, or one at a corner). Together with the balance condition (a positive
combination of the gap gradients vanishes) this is a system of polynomial equations. Newton's
method solves it to many digits, and lattice reduction finds the integer polynomial that the
size is a root of. The polynomial is identified numerically, not proved; the certificates do
not depend on it.
"""
import json, math, os, subprocess, sys
from fractions import Fraction as F
import numpy as np
from mpmath import mp, mpf, cos, sin, pi, sqrt
from scipy.optimize import linprog
from scipy.linalg import qr
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, os.path.join(ROOT, "tools"))
CODE = {"square-square": (4, 4), "square-triangle": (4, 3), "square-circle": (4, 0), "tri-square": (3, 4), "tri-triangle": (3, 3), "tri-circle": (3, 0)}
class Dual:
    """Value with a sparse gradient."""
    __slots__ = ("v", "g")
    def __init__(s, v, g=None): s.v, s.g = v, g or {}
    def __add__(s, o):
        if not isinstance(o, Dual): return Dual(s.v + o, s.g)
        g = dict(s.g)
        for k, w in o.g.items(): g[k] = g.get(k, 0) + w
        return Dual(s.v + o.v, g)
    __radd__ = __add__
    def __neg__(s): return Dual(-s.v, {k: -w for k, w in s.g.items()})
    def __sub__(s, o): return s + (-o)
    def __rsub__(s, o): return -s + o
    def __mul__(s, o):
        if not isinstance(o, Dual): return Dual(s.v * o, {k: w * o for k, w in s.g.items()})
        g = {k: w * o.v for k, w in s.g.items()}
        for k, w in o.g.items(): g[k] = g.get(k, 0) + w * s.v
        return Dual(s.v * o.v, g)
    __rmul__ = __mul__
def start(table, n):
    """The covering to refine: the best one in runs/ if there is one, otherwise the certificate."""
    p = f"{ROOT}/runs/{table}_{n}.txt"
    if os.path.exists(p): return max((l for l in open(p) if len(l.split()) == 4 + 3 * n), key=lambda l: float(l.split()[3]))
    name = f"{table}_{n:02d}.json"; q = f"{ROOT}/certificates/{name}"
    c = json.load(open(q if os.path.exists(q) else f"{ROOT}/certificates/known/{name}")); f = 1 + 1e-9  # undo the shrinking
    x = [v for a, b, u in c["pieces"] for v in (float(F(a)) * f, float(F(b)) * f, 2 * math.atan(float(F(u))))]
    return " ".join(map(repr, [*CODE[table], n, float(F(c["size"])) * f, *x]))
def solve(table, n, digits=120):
    line = start(table, n)
    out = subprocess.run([os.environ.get("ACTIVE", f"{ROOT}/build/active")], input=line, capture_output=True, text=True).stdout.splitlines()
    head = out[0].split(); M, K, s0 = int(head[1]), int(head[2]), float(head[4]); x0 = list(map(float, head[5:]))
    rows = []
    for l in out[1:]:
        f = l.split(); c = int(f[1]); e = [tuple(map(int, q.split("."))) for q in f[2:2 + c]]; r = f[2 + c:]
        rows.append((c, e, int(r[0]), [float(v) for v in r[4:]]))
    # multipliers: a sparse positive combination of gradients that vanishes
    A = np.zeros((3 * n + 1, len(rows)))
    for j, (c, e, w, g) in enumerate(rows):
        for q, (p, _) in enumerate(e): A[3 * p:3 * p + 3, j] += g[3 * q:3 * q + 3]
        A[3 * n, j] = 1
    res = linprog(np.random.default_rng(0).random(len(rows)), A_eq=A, b_eq=np.r_[np.zeros(3 * n), 1], bounds=(0, None), method="highs-ds")
    if res.status != 0:   # tolerate small residuals
        res = linprog(np.r_[np.zeros(len(rows)), 1], A_ub=np.block([[A[:-1], -np.ones((3 * n, 1))], [-A[:-1], -np.ones((3 * n, 1))]]), b_ub=np.zeros(6 * n), A_eq=np.r_[A[-1], 0][None], b_eq=[1], bounds=(0, None), method="highs-ds")
        if res.x[-1] > 1e-6: raise RuntimeError(f"no balance, residual {res.x[-1]:.1e}")
    keep = [j for j in range(len(rows)) if res.x[j] > 1e-9]; use = [rows[j] for j in keep]
    pieces = sorted({p for r in use for p, _ in r[1]}); names = [(p, c) for p in pieces for c in range(3)]
    mp.dps = digits + 25
    h = mpf(1) / 2 if M == 4 else sqrt(mpf(3)) / 6
    def walls(e, S):
        if K == 4: a = -pi / 2 + e * pi / 2; return cos(a), sin(a), S * (mpf(1) / 2)
        a = -pi / 2 + 2 * pi * e / 3; return cos(a), sin(a), S * (sqrt(mpf(3)) / 6)
    def equations(val, S):
        S = Dual(S, {"s": mpf(1)}); L = {}
        def edge(p, k):
            if (p, k) not in L:
                t = val[p, 2] + 2 * pi * k / M; c, s = cos(t), sin(t); X, Y = val[p, 0], val[p, 1]
                L[p, k] = (Dual(c, {(p, 2): -s}), Dual(s, {(p, 2): c}), Dual(X * c + Y * s + h, {(p, 0): c, (p, 1): s, (p, 2): -X * s + Y * c}))
            return L[p, k]
        def meet(a, b, c): return a[2] * (b[0] * c[1] - b[1] * c[0]) + b[2] * (c[0] * a[1] - c[1] * a[0]) + c[2] * (a[0] * b[1] - a[1] * b[0])
        R = []
        for c, e, w, _ in use:
            E = [edge(*q) for q in e]
            if c == 3: R.append(meet(*E))
            elif c == 2 and K == 0:
                a, b = E; d = a[0] * b[1] - a[1] * b[0]; u = a[2] * b[1] - b[2] * a[1]; v = a[0] * b[2] - b[0] * a[2]; R.append(u * u + v * v - S * S * d * d)
            elif c == 2:
                nx, ny, o = walls(w % 10 if w >= 100 else w, S); R.append(meet(E[0], E[1], (Dual(nx), Dual(ny), o)))
            elif K == 0: R.append(E[0][2] - S)
            else:
                a, b = walls((w - 100) // 10, S), walls((w - 100) % 10, S); d = a[0] * b[1] - a[1] * b[0]
                R.append(E[0][2] - E[0][0] * ((a[2] * b[1] - b[2] * a[1]) * (1 / d)) - E[0][1] * ((b[2] * a[0] - a[2] * b[0]) * (1 / d)))
        return R
    val = {k: mpf(x0[3 * k[0] + k[1]]) for k in names}; S = mpf(s0)
    # starting multipliers for these equations (their scale differs from the depth functions)
    R = equations(val, S); G = np.array([[float(r.g.get(k, 0)) for r in R] for k in names]); u, sv, vt = np.linalg.svd(G); m = vt[-1]
    if len(R) > len(names): m = np.array([res.x[j] for j in keep])
    m = m * np.sign(m.sum()); m0 = [mpf(v) for v in m]; mul = m0[:]
    unk = names + ["s"] + [("m", j) for j in range(len(R))]
    def F(vec):
        v = dict(zip(unk, vec)); R = equations({k: v[k] for k in names}, v["s"]); mu = [v["m", j] for j in range(len(R))]
        return [r.v for r in R] + [sum(mu[j] * R[j].g.get(k, 0) for j in range(len(R))) for k in names] + [sum(a * b for a, b in zip(mu, m0)) - sum(a * a for a in m0)]
    vec = [val[k] for k in names] + [S] + mul; free = None
    for it in range(14):
        f = F(vec); err = max(abs(v) for v in f)
        if err < mpf(10) ** (-digits): break
        eps = mpf(10) ** (-(mp.dps // 2)); J = []
        for i in (free if free is not None else range(len(vec))):
            w = vec[:]; w[i] += eps; J.append([(a - b) / eps for a, b in zip(F(w), f)])
        if free is None:  # directions that change nothing are held fixed
            Jd = np.array([[float(v) for v in c] for c in J]).T; q, r, piv = qr(Jd, pivoting=True); d = np.abs(np.diag(r)); rank = int((d > 1e-7 * d[0]).sum())
            free = sorted(piv[:rank]); J = [J[i] for i in free]
        a = mp.matrix(len(free), len(free)); b = mp.matrix(len(free), 1)
        for i in range(len(free)):
            for j in range(i + 1): a[i, j] = a[j, i] = mp.fdot(J[i], J[j])
            b[i] = -mp.fdot(J[i], f)
        step = mp.cholesky_solve(a, b)
        for i, k in enumerate(free): vec[k] += step[i]
    return vec[len(names)], err, len(use), len(pieces), s0
def polynomial(v, maxdeg, digits):
    from flint import fmpz_mat, fmpz
    for deg in range(1, maxdeg + 1):
        d = min(digits - 5, 40 + 9 * deg) if digits > 60 else digits - 5; scale = mpf(10) ** d
        rows = [[int(i == j) for j in range(deg + 1)] + [int(mp.nint(scale * v ** i))] for i in range(deg + 1)]
        L = fmpz_mat([[fmpz(q) for q in r] for r in rows]).lll(); c = [int(L[0, j]) for j in range(deg + 1)]
        size = max(abs(q) for q in c)
        if size == 0: continue
        # a chance relation has coefficients near 10^(d/(deg+1)); demand far smaller ones, and an exact root
        if mp.log10(size) < 0.55 * d / (deg + 1) and abs(sum(q * v ** i for i, q in enumerate(c))) < mpf(10) ** (-(digits - 12)) * size * 50 ** deg:
            return c if c[-1] > 0 else [-q for q in c]
    return None
if __name__ == "__main__":
    t, n = sys.argv[1].rsplit(":", 1); digits = int(sys.argv[2]) if len(sys.argv) > 2 else 150; md = int(sys.argv[3]) if len(sys.argv) > 3 else 12
    v, err, eq, pc, s0 = solve(t, int(n), digits); print(f"{t} n={n}: {eq} critical points on {pc} pieces, residual {mp.nstr(err, 3)}, moved {mp.nstr(v - s0, 3)}"); print("size", mp.nstr(v, 40))
    c = polynomial(v, md, digits)
    print("root of", " + ".join(f"{q}*s^{i}" for i, q in reversed(list(enumerate(c))) if q).replace("+ -", "- ") if c else f"nothing found up to degree {md}")
