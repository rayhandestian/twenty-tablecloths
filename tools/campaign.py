"""Keep the CPU busy on covering searches and spend time where it is most useful.

  campaign.py <hours> table:n,n-n,... [table:...]

PATIENCE=<factor> in the environment lengthens the first run of every task.

Results go to runs/<table>_<n>.txt (one covering per line). Time per task is logged in
runs/log.jsonl. Entries where we trail the published size get the most time.
Run `make` first. Two engines: evolve (cut-and-splice) and search (single walker, also with mirror symmetry).
"""
import json, os, random, subprocess, sys, time
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PUB = json.load(open(f"{ROOT}/data/published.json"))
SYMS = {"square-square": "c2 c4 d45 d0", "square-triangle": "d90 c3", "square-circle": "d0 c2 c3 c4 c5", "tri-square": "c2 d45 d0 c4", "tri-triangle": "c3 d90", "tri-circle": "d0 c3 c2 c5 c6"}
BIN = os.environ.get("BIN", f"{ROOT}/build")
def allowed(table, n, mode):
    if mode[0] != "c": return True
    k = int(mode[1:]); m = PUB[table]["shape"]
    return n >= k and (n % k == 0 or (n % k == 1 and m % k == 0))
def lines(table, n):
    p = f"{ROOT}/runs/{table}_{n}.txt"
    if os.path.exists(p):
        for l in open(p):
            f = l.split(None, 4)
            if len(f) == 5: yield float(f[3]), l
def best_of(table, n): return max((s for s, _ in lines(table, n)), default=0)
def published(table, n):
    r = PUB[table]["records"].get(str(n)); return (r["value"], r["slack"]) if r else (0, 0)
def guess(table, n):
    for m in range(n - 1, 0, -1):
        v = max(best_of(table, m), published(table, m)[0])
        if v > 0: return v * (n / m) ** 0.5 * 0.985
    return 1.0
def tidy(table, n, keep=60):
    """Keep the best few distinct coverings in the file."""
    L = sorted(lines(table, n), key=lambda t: -t[0]); out, last = [], 9e9
    for s, l in L:
        if last - s > 1e-9: out.append(l); last = s
        if len(out) >= keep: break
    if L: open(f"{ROOT}/runs/{table}_{n}.txt", "w").writelines(reversed(out))
def main():
    hours = float(sys.argv[1]); spec = {}
    for a in sys.argv[2:]:
        t, _, r = a.partition(":"); ns = []
        for part in r.split(","):
            lo, _, hi = part.partition("-"); ns += range(int(lo), int(hi or lo) + 1)
        spec[t] = ns
    end = time.time() + hours * 3600; spent = {}; running = []; log = os.environ.get("LOG", f"{ROOT}/runs/log2.jsonl")
    if os.path.exists(log):
        for l in open(log):
            e = json.loads(l); k = (e["table"], e["n"], e["engine"], e["mode"]); spent[k] = spent.get(k, 0) + e["sec"]
    slots = int(os.environ.get("SLOTS", "2"))
    while time.time() < end or running:
        for r in running[:]:
            if r["p"].poll() is not None:
                running.remove(r); t, n = r["table"], r["n"]; b = best_of(t, n); v, sl = published(t, n); tidy(t, n)
                open(log, "a").write(json.dumps({"t": round(time.time()), "table": t, "n": n, "engine": r["engine"], "mode": r["mode"], "sec": r["sec"], "before": r["before"], "best": b}) + "\n")
                if b > r["before"] + 1e-7:
                    tag = "NEW RECORD" if v and b > v + sl + 1e-7 else ("ties" if v and b >= v - 1e-6 else ("first value" if not v else "behind"))
                    print(f"{time.strftime('%H:%M:%S')} {t:16s} n={n:2d} {r['engine']:6s} {r['mode']:5s} {r['before']:.7f} -> {b:.7f}  published {v:.6f}  {tag}", flush=True)
        while len(running) < slots and time.time() < end:
            busy = {(r["table"], r["n"], r["engine"], r["mode"]) for r in running}; cand = []
            for t, ns in spec.items():
                for n in ns:
                    v, _ = published(t, n); b = best_of(t, n); w = 3.0 if v and b < v - 1e-6 else 1.0
                    for eng, mode in [("evolve", "none"), ("search", "none")] + [("evolve" if m[0] == "c" and n >= 14 else "search", m) for m in SYMS[t].split()]:
                        if not allowed(t, n, mode) or (t, n, eng, mode) in busy: continue
                        s = spent.get((t, n, eng, mode), 0) + 1e-3
                        need = (n / 12) ** 1.6 * (2.0 if (eng, mode) == ("evolve", "none") else 1.0) * (0.5 if eng == "search" and n > 18 else 1.0)
                        cand.append((s / (w * need), random.random(), t, n, eng, mode))
            _, _, t, n, eng, mode = min(cand)
            s = spent.get((t, n, eng, mode), 0); base = (25 if eng == "evolve" else 10) * float(os.environ.get("PATIENCE", "1"))
            sec = int(min(420, max(base, s * 0.8) * max(1, (n / 16) ** 1.3)))
            b = best_of(t, n); v = published(t, n)[0]; known = max(b, v) or guess(t, n)
            env = dict(os.environ)
            if t == "square-square" and int(n ** .5 + 1e-9) ** 2 != n: env["OPENSIDES"] = "1"
            args = [f"{BIN}/{eng}", str(PUB[t]["shape"]), str(PUB[t]["container"]), str(n), repr(known), str(sec), str(random.randrange(1 << 30)), f"{ROOT}/runs/{t}_{n}.txt", repr(0.985 * known), mode]
            if mode in ("none", "c2") and eng == "evolve" or mode == "none":
                if b and random.random() < (0.75 if n > 36 else 0.4): args.append(f"{ROOT}/runs/{t}_{n}.txt")
            p = subprocess.Popen(args, stdout=subprocess.DEVNULL, env=env)
            spent[(t, n, eng, mode)] = s + sec; running.append({"p": p, "table": t, "n": n, "engine": eng, "mode": mode, "sec": sec, "before": b})
        time.sleep(0.3)
main()
