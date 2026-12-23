"""The search programs must reach known best sizes and must never report more.

The third case is the one that once went wrong: with a quarter-turn symmetry, 12 squares can
leave one large hole in the middle that the tightening step does not see. The programs have to
reject those layouts, and the test makes sure that this check really gets used.
"""
import os, re, subprocess, sys, tempfile
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CASES = [  # program, shape, container, n, start size, symmetry, seconds, known best, must reach it
    ("search", 4, 4, 3, 1.26, "none", 3, 1.2720196495, True, "3 squares on a square (Dudeney, proved)"),
    ("search", 4, 4, 7, 2.20, "none", 4, 2.2071067812, True, "7 squares on a square (Green)"),
    ("search", 4, 4, 12, 3.01, "c4", 14, 3.0158888646, False, "12 squares, quarter-turn symmetry"),
    ("search", 4, 0, 4, 0.98, "d0", 3, 1.0, True, "4 squares on a circle (Green, proved)"),
    ("search", 3, 3, 6, 2.30, "d90", 4, 7 / 3, True, "6 triangles on a triangle (Cantrell)"),
    ("evolve", 4, 4, 13, 3.12, "none", 14, 3.1329778570, True, "13 squares on a square (this repository)"),
    ("evolve", 3, 0, 6, 0.86, "none", 5, 0.8660254038, True, "6 triangles on a circle"),
]
bad = 0
with tempfile.TemporaryDirectory() as d:
    for prog, M, K, n, s0, sym, sec, known, reach, name in CASES:
        out = subprocess.run([f"{ROOT}/build/{prog}", str(M), str(K), str(n), str(s0), str(sec), "1", f"{d}/out.txt", "0", sym], capture_output=True, text=True, timeout=sec + 60).stdout
        best = float(re.search(r"best=([0-9.]+)", out).group(1)); holes = int(re.search(r"\((\d+) rejected for a hole\)", out).group(1))
        ok = best <= known + 2e-9 and (best >= known - 2e-7 or not reach) and (reach or holes > 0)
        bad += not ok
        print(f"{'ok  ' if ok else 'FAIL'}  {prog} {name}: {best:.9f}, best known {known:.9f}, {holes} layouts rejected for a hole")
print("search tests passed" if not bad else f"{bad} search tests FAILED"); sys.exit(bad > 0)
