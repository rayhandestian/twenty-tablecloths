"""Draw the new records in the style of Erich Friedman's Packing Center (packing-center/*.gif).

Same file names and pixel sizes as the pictures they would replace: grey table, thin black
outlines, white ground. sizes.txt lists the new values.
"""
import glob, json, math, os
from fractions import Fraction as F
from PIL import Image, ImageDraw
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); PUB = json.load(open(f"{ROOT}/data/published.json"))
PIXELS = {13: (293, 294), 15: (263, 264), 22: (285, 339), 23: (285, 285), 31: (285, 285)}  # others are 284 x 284
os.makedirs(f"{ROOT}/packing-center", exist_ok=True)
for f in glob.glob(f"{ROOT}/packing-center/*"): os.remove(f)
rows = []
for p in sorted(glob.glob(f"{ROOT}/certificates/square-square_*.json")):
    c = json.load(open(p)); n = c["n"]; s = float(F(c["size"])); r = PUB["square-square"]["records"][str(n)]
    if s <= r["value"] + r["slack"]: continue
    P = []
    for x, y, u in c["pieces"]:
        x, y, t = float(F(x)), float(F(y)), 2 * math.atan(float(F(u)))
        P.append([(x + math.cos(t + a) / math.sqrt(2), y + math.sin(t + a) / math.sqrt(2)) for a in (math.pi / 4 + k * math.pi / 2 for k in range(4))])
    xs = [q[0] for poly in P for q in poly] + [-s / 2, s / 2]; ys = [q[1] for poly in P for q in poly] + [-s / 2, s / 2]
    W, H = PIXELS.get(n, (284, 284)); k = min((W - 1) / (max(xs) - min(xs)), (H - 1) / (max(ys) - min(ys)))
    ox, oy = (W - 1 - k * (max(xs) + min(xs))) / 2, (H - 1 + k * (max(ys) + min(ys))) / 2
    at = lambda q: (round(ox + k * q[0]), round(oy - k * q[1]))
    im = Image.new("RGB", (W, H), "white"); d = ImageDraw.Draw(im)
    d.rectangle([at((-s / 2, s / 2)), at((s / 2, -s / 2))], fill=(206, 206, 206))
    for poly in P: d.polygon([at(q) for q in poly], outline="black")
    im.quantize(16).save(f"{ROOT}/packing-center/scs{n}.gif")
    cut = lambda v: f"{math.floor(v * 1e5) / 1e5:.5f}"
    rows.append(f"scs{n}.gif   n = {n:2d}   A = {cut(s * s)}+   side = {cut(s)}+   (listed: A = {cut(r['value'] ** 2 + 1e-9)}+, {r['by'] if r['by'] != 'trivial' else 'trivial grid, no picture'})")
open(f"{ROOT}/packing-center/sizes.txt", "w").write("Squares covering squares: improved coverings. Exact coordinates are in certificates/.\nCompared with the page as of 22 December 2026. Decimals are cut off, not rounded.\n\n" + "\n".join(rows) + "\n")
print("\n".join(rows))
