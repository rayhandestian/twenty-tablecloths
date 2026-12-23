"""Rewrite the records table in README.md from the certificates."""
import glob, json, math, os, re
from fractions import Fraction as F
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); PUB = json.load(open(f"{ROOT}/data/published.json"))
KEY = {("square", "square"): "square-square", ("square", "circle"): "square-circle", ("square", "triangle"): "square-triangle", ("triangle", "square"): "tri-square", ("triangle", "triangle"): "tri-triangle", ("triangle", "circle"): "tri-circle"}
def floor(v, d): return f"{math.floor(F(v) * 10 ** d) / 10 ** d:.{d}f}"
rows = []
for p in glob.glob(f"{ROOT}/certificates/*.json"):
    c = json.load(open(p)); r = PUB[KEY[c["shape"], c["container"]]]["records"].get(str(c["n"])); s = F(c["size"])
    if not r or float(s) <= r["value"] + r["slack"]: continue
    what = "radius" if c["container"] == "circle" else "side"
    by = "only the plain grid" if r["by"] == "trivial" else f"{r['by']}, {r['date']}"
    rows.append((list(KEY.values()).index(KEY[c["shape"], c["container"]]), c["n"], f"| {c['n']} {c['shape']}s | {c['container']} | {floor(r['value'], 5)} | **{floor(s, 7)}** | {by} |"))
rows.sort()
table = "| Pieces | Covering a | Listed | New side or radius | Listed entry by |\n|---|---|--:|--:|---|\n" + "\n".join(r[2] for r in rows)
t = open(f"{ROOT}/README.md").read()
t = re.sub(r"<!-- records:start -->.*?<!-- records:end -->", lambda m: f"<!-- records:start -->\n{table}\n<!-- records:end -->", t, flags=re.S)
open(f"{ROOT}/README.md", "w").write(t); print(len(rows), "records in README")
