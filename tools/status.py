"""Compare our best coverings with the published sizes."""
import json, os, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); PUB = json.load(open(f"{ROOT}/data/published.json"))
sys.argv = [sys.argv[0]] + sys.argv[1:]
import glob
tot = {}
for t in PUB:
    rows = []
    ns = sorted({int(n) for n in PUB[t]["records"]} | {int(p.rsplit("_", 1)[1][:-4]) for p in glob.glob(f"{ROOT}/runs/{t}_*.txt")})
    for n in ns:
        p = f"{ROOT}/runs/{t}_{n}.txt"; b = 0
        if os.path.exists(p):
            for l in open(p):
                f = l.split(None, 4)
                if len(f) == 5: b = max(b, float(f[3]))
        r = PUB[t]["records"].get(str(n)); v, sl = (r["value"], r["slack"]) if r else (0, 0)
        st = "?" if not b else "first" if not v else "NEW" if b > v + sl + 1e-7 else "tie" if b >= v - 1e-6 else "behind"
        tot[st] = tot.get(st, 0) + 1
        rows.append(f"{n}:{b:.5f}{'' if not v else f'({b - v:+.1e})'}{'*' if st == 'NEW' else '' if st in ('tie', 'first') else '!' if st == 'behind' else '?'}")
    print(t, " ".join(rows)); print()
print(tot, "   * beats published, ! behind")
