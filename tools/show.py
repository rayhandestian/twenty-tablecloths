"""Quick look at the best covering per n in a run file: show.py out.png file n [n ...]"""
import sys, math
import matplotlib; matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Polygon, Circle
def load(path):
    best = {}
    for line in open(path):
        f = line.split(); M, k, n = map(int, f[:3]); s = float(f[3]); x = list(map(float, f[4:]))
        key = (M, k, n)
        if key not in best or s > best[key][0]: best[key] = (s, x)
    return best
def corners(M, cx, cy, th):
    R = 1 / (2 * math.sin(math.pi / M))
    return [(cx + R * math.cos(th + (2 * j + 1) * math.pi / M), cy + R * math.sin(th + (2 * j + 1) * math.pi / M)) for j in range(M)]
def draw(ax, M, k, n, s, x, label=True):
    for i in range(n):
        cx, cy, th = x[3 * i:3 * i + 3]
        ax.add_patch(Polygon(corners(M, cx, cy, th), closed=True, fc=plt.cm.hsv((M * th / (2 * math.pi)) % 1.0), alpha=0.33, ec="black", lw=0.9))
        if label: ax.text(cx, cy, str(i), ha="center", va="center", fontsize=8)
    if k == 0: ax.add_patch(Circle((0, 0), s, fill=False, ec="red", lw=1.6)); r = s
    else:
        R = s / (2 * math.sin(math.pi / k)); r = R if k == 3 else s / 2
        ax.add_patch(Polygon([(R * math.cos(-math.pi / 2 + (2 * j - 1) * math.pi / k), R * math.sin(-math.pi / 2 + (2 * j - 1) * math.pi / k)) for j in range(k)], closed=True, fill=False, ec="red", lw=1.6))
    ax.set_xlim(-r - .45, r + .45); ax.set_ylim(-r - .45, r + .45); ax.set_aspect("equal"); ax.axis("off")
    ax.set_title(f"n={n}  size={s:.6f}", fontsize=10)
if __name__ == "__main__":
    out, path, ns = sys.argv[1], sys.argv[2], list(map(int, sys.argv[3:]))
    B = load(path); keys = [k for k in sorted(B) if k[2] in ns]
    c = min(3, len(keys)); r = -(-len(keys) // c)
    fig, axs = plt.subplots(r, c, figsize=(5.2 * c, 5.4 * r), squeeze=False)
    for a in axs.flat: a.axis("off")
    for a, key in zip(axs.flat, keys): draw(a, *key, *B[key])
    plt.tight_layout(); plt.savefig(out, dpi=80)
