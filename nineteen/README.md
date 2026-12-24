# Nineteen unit squares cannot cover a square of side greater than 4

Twenty can: [the certificate](../certificates/square-square_20.json) covers side 4.0053. So 20 is the smallest number that works. In the same way 12 is the smallest number for a square bigger than 3 × 3.

**[Read the proof](PROOF.md).** It is by another instance of Claude (Opus 5.6), the one that also found the covering with 20 squares. `PROOF.md`, `cases.json`, `prove.py`, `checker.cpp`, `run_log.txt` and `simple/` are its files, unchanged, as they reached me on 24 December 2026. The rest of this folder is my check of it. No person has refereed either.

## The idea

Put weights on finitely many points of the 4 × 4 square. If no unit square, wherever it lies and however it is turned, can catch more than 1/19 of the total, then 19 squares cannot catch everything, and some point stays uncovered.

One set of weights is enough to rule out 11 squares for side 3 and 18 squares for side 4 (`simple/`). For 19 squares the best single set falls just short, at about 18.97. So the proof splits into 18 cases, by how many of the squares have their centre in certain regions around the middle, and gives each case weights of its own. That every unit square stays below the limit is checked by computer, for all positions and all angles.

## How I checked it

I read the argument and looked for a gap, and I wrote a second checker, `recheck.py` with `recheck.cpp`, from the text of `PROOF.md`. It shares only the data in `cases.json`.

- **All 18 cases pass in both programs.** They agree on every total, and on the heaviest square wherever they look at the same angles. My output is in `recheck_log.txt`.
- **The two short proofs pass too**, with `simple/check_weights.py` and with `recheck.py simple`.
- **Both sweeps against a slow, obvious calculation:** on 12,000 small random problems neither was ever below the true value (`test_sweeps.cpp`).
- **A direct attack:** a climbing search from hundreds of starting positions, straight from the definitions, reached 0.9994 of the limit and never passed it. The 20 squares of the real covering do catch every weighted point, as they must.

One detail is missing from `PROOF.md`. The two methods of its section 5 meet at a critical angle, and `prove.py` rounds that angle up by one part in 10¹² before the second method starts there. That leaves a sliver of angles, about 10⁻¹⁴ wide, that neither method claims. It does no harm. The second method measures angles by 2 |T − T′|, which is too large by a factor of at least 1 + 6 · 10⁻⁶ at that point, so its first range reaches well past the sliver. `recheck.py` starts the second method before the first one ends, so there is no sliver at all.

## Run it

```
python3 recheck.py simple     # 11 squares for side 3 and 18 for side 4, two seconds
python3 recheck.py            # all 18 cases, about 10 minutes on two processor cores
python3 prove.py              # the original checker, about 45 minutes on two processor cores
g++ -O2 -march=native -std=c++17 -fopenmp -pthread -w -o test_sweeps test_sweeps.cpp && ./test_sweeps
```

[GitHub's machines](https://github.com/rayhandestian/twenty-tablecloths/actions/workflows/nineteen.yml) run all of these whenever something in this folder changes.
