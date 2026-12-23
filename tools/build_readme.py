"""Rewrite the records table in README.md from the certificates."""
import glob, json, math, os, re
from fractions import Fraction as F
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); PUB = json.load(open(f"{ROOT}/data/published.json"))
KEY = {("square", "square"): "square-square", ("square", "circle"): "square-circle", ("square", "triangle"): "square-triangle", ("triangle", "square"): "tri-square", ("triangle", "triangle"): "tri-triangle", ("triangle", "circle"): "tri-circle"}
def floor(v, d): return f"{math.floor(F(v) * 10 ** d) / 10 ** d:.{d}f}"
def listed(r):
    """The listed side, to as many digits as the printed decimals determine."""
    d = 5
    while d > 1 and floor(r["value"] + 1e-9, d) != floor(r["value"] + r["slack"] * 0.999, d) and r["slack"] > 0: d -= 1
    return floor(r["value"] + 1e-9, d)
def main():
    rows = []
    for p in glob.glob(f"{ROOT}/certificates/*.json"):
        c = json.load(open(p)); r = PUB[KEY[c["shape"], c["container"]]]["records"].get(str(c["n"])); s = F(c["size"])
        if not r or float(s) <= r["value"] + r["slack"]: continue
        by = "only the plain grid" if r["by"] == "trivial" else f"{r['by']}, {r['date']}"
        rows.append((list(KEY.values()).index(KEY[c["shape"], c["container"]]), c["n"], c["shape"], c["container"], f"{listed(r)} | **{floor(s, 7)}** | {by} |"))
    rows.sort()
    if all(r[0] == 0 for r in rows):    # only squares covering a square, so the count says it all
        table = "| Squares | Listed side | New side | Listed entry by |\n|--:|--:|--:|---|\n" + "\n".join(f"| {r[1]} | {r[4]}" for r in rows)
    else:
        table = "| Pieces | Covering a | Listed | New side or radius | Listed entry by |\n|---|---|--:|--:|---|\n" + "\n".join(f"| {r[1]} {r[2]}s | {r[3]} | {r[4]}" for r in rows)
    t = open(f"{ROOT}/README.md").read()
    t = re.sub(r"<!-- records:start -->.*?<!-- records:end -->", lambda m: f"<!-- records:start -->\n{table}\n<!-- records:end -->", t, flags=re.S)
    # how the other entries compare
    REMARK = {("square-circle", 15): "; the layout in the picture tightens to 1.99056, so the listed number seems to be rounded up and mine is slightly larger than the picture, but I do not count it as a record", ("square-square", 45): "; the layout in the picture tightens to 6.24696, an area of 39.024, and the page prints 39.042, so two digits may be swapped"}
    NAME = {"square-square": "squares on a square", "square-circle": "squares on a circle", "square-triangle": "squares on a triangle", "tri-square": "triangles on a square", "tri-triangle": "triangles on a triangle", "tri-circle": "triangles on a circle"}
    same, below = 0, []
    for p in glob.glob(f"{ROOT}/certificates/known/*.json") + [f"{ROOT}/certificates/square-square_12.json"]:
        c = json.load(open(p)); k = KEY[c["shape"], c["container"]]; r = PUB[k]["records"][str(c["n"])]; v = float(F(c["size"]))
        if v >= r["value"] - 2e-6: same += 1
        else: below.append((k, c["n"], r["value"], v))
    total = len(rows) + same + len(below)
    text = f"The search was run on all {total} entries of the six pages about squares and triangles covering squares, triangles and circles (for squares on a square, up to 49). It beats {len(rows)} of them and reproduces {same} to every printed digit."
    if below:
        text += f" In the remaining {len(below)} the printed number is slightly larger than the best I could reach: " + "; ".join(f"{n} {NAME[k]} ({floor(v0 + 1e-9, 5).rstrip('0')} listed, {floor(v, 5)} found{REMARK.get((k, n), '')})" for k, n, v0, v in sorted(below)) + "."
    t = re.sub(r"<!-- summary:start -->.*?<!-- summary:end -->", lambda m: f"<!-- summary:start -->\n{text}\n<!-- summary:end -->", t, flags=re.S)
    open(f"{ROOT}/README.md", "w").write(t); print(len(rows), "records in README;", same, "reproduced;", below)

if __name__ == "__main__": main()
