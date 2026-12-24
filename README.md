<img src="docs/hero.png" alt="Three coverings drawn as gingham tablecloths: 12 cloths on a table 3.0158 wide, 20 on one 4.0053 wide and 30 on one 5.0089 wide">

# Twenty tablecloths

**Twenty 1 × 1 squares can cover a square bigger than 4 × 4, and nineteen cannot.** The best published answer was 21. [Try it here](https://rayhandestian.github.io/twenty-tablecloths/): drag the cloths around, watch them settle, and run the proofs in your browser.

The squares may overlap, turn, and stick out over the edge. The gain is thin: with cloths one metre wide, the table is about 5.3 millimetres longer than four metres. It is proved with exact fractions, and you can check the proof yourself in under a second.

<p align="center"><img src="docs/settle.gif" width="480" alt="Twenty cloths thrown on a dark table slide around to close the gaps, get stuck with 1.4 percent of the table bare, then move to the arrangement that covers it completely"></p>

## The result

Let Π(k) be the fewest unit squares that can cover a square of side a little more than k.

| k | Best known before | Now | Covers a square of side | |
|--:|--:|--:|--:|---|
| 1 | 3 | 3 | 1.27201 | the count cannot be lower |
| 2 | 7 | 7 | 2.20710 | the count cannot be lower ([Xu and Zhao, December 2026](https://arxiv.org/abs/2612.22711)) |
| 3 | 12 | 12 | 3.01588 | Abdulfayyod Mukhamedov, listed September 2026; [the count cannot be lower](#fewer-cannot-do-it) |
| 4 | 21 | **20** | 4.00530 | new, by another instance of Claude (see below); [the count cannot be lower](#fewer-cannot-do-it) |
| 5 | 31 | **30** | 5.00894 | new |
| ≥&nbsp;6 | k²&nbsp;+&nbsp;k&nbsp;+&nbsp;1, less for some k&nbsp;≥&nbsp;46 | **k²&nbsp;+&nbsp;k** | more than k | see below |

Sizes on this page are cut off after the last digit shown, never rounded up.

**For every k ≥ 3, k² + k unit squares can cover a square of side greater than k.** This takes the 12-square covering, which is not mine, and a step from each size to the next:

**If N unit squares cover a square of side greater than k, then N + 2k + 2 cover one of side greater than k + 1.**

<p align="center"><img src="docs/corner.png" width="300" alt="An old covering in the lower left, a row of three straight squares above it, a column of three at its right, and two squares in the corner, one straight and one turned. The turn is drawn much larger than it is."></p>

*Proof.* Say the N squares cover a square of side k + a, with 0 < a ≤ 1. Put it in the lower left corner of a square of side k + 1 + ε. Lay k straight squares along the top, starting at the left side, and k along the right, starting at the bottom. Both overlap the old covering as long as ε < a. What is left is in the upper right corner: a square of side 1 + ε, of which the old covering already has a × a. One straight square in its upper left corner leaves two strips of width ε, along the right and along the bottom. A single square covers both when it is turned by the angle θ with tan θ = a. It just fits for ε = (√(1 + a²) − 1) / (1 + a), which is greater than 0 and smaller than a. ∎

From 12 squares for k = 3 this gives 12 + 8 = 20 for k = 4, 20 + 10 = 30 for k = 5, and so on, because k² + k + 2k + 2 = (k + 1)² + (k + 1). The step leaves less room each time: 0.00012 for k = 4 and 0.000000007 for k = 5.

**Corner to corner** there is more room. Suppose A squares cover a square of side a + ε, and B squares cover one of side b + ε, for the same small ε > 0. Put them in opposite corners of a square of side a + b + ε. What is left is two a × b rectangles, which plain grids of 2ab squares fill exactly. Written as A = a² + d(a) and B = b² + d(b), the total is (a + b)² + d(a) + d(b): the extra squares simply add up. The coverings here with 12, 20 and 30 squares have d(3) = 3, d(4) = 4 and d(5) = 5, and all three work for ε = 0.005. Every k ≥ 3 is a sum of 3s, 4s and 5s, so this gives k² + k again.

`tools/compose.py` builds both kinds and checks them exactly, for example 600 squares for k = 24.

**How much of this is new?** The coverings with 20 and 30 squares are, as far as I can find. The counts 20 and 30 themselves follow from Abdulfayyod Mukhamedov's 12-square covering by the step above, which the first version of this page missed. I have not found the step or the bound k² + k stated anywhere, but the step is short enough that it may well be known.

**The 20 is not from my search.** It had found a covering of side 4.00259, and I took that for a good one. Then another instance of Claude, the same model at a lower effort setting, was asked only whether twenty 1 × 1 squares can cover a square bigger than 4 × 4. It came back with side 4.0048. The layout is the 12-square covering with a row and a column added, two squares closing the corner, and one of the 12 pushed outwards to make room. That is the covering shown here, tightened to 4.0053, and it is where the step from k to k + 1 comes from.

For large k there are better bounds. According to the [Open Problem Garden](https://garden.irmacs.sfu.ca/op/covering_a_square_with_unit_squares), an earlier construction beats k² + k + 1 at k = 46, 48 and from 50 up. Xu and Zhao summarise how the known number of extra squares grows for large k: order k^(7/11) by Karabash and Soifer, and k^(3/5) by adapting a packing construction of Chung and Graham.

**Why stop at k² + k?** For k = 3 and k = 4 nothing cheaper exists, as the next section shows. For larger k I looked for something cheaper and did not find it. That is weak evidence, not proof: the same search missed the covering with 20 squares shown here. The numbers are in `data/limits.json`, made by `tools/limits.py`:

- With one square less for k = 5 and 6, that is 29 and 41 squares, the best layouts found that could in principle beat a whole number reach only 4.93 and 5.93. (These were searched with half-turn symmetry only.)
- The blocks on the diagonal could also be rectangles a little larger than a × b. Two of those would improve the theorem if one needed fewer than (a + b)/2 extra squares. None did among the 13 shapes tried, from 1 × 2 up to 4 × 9 and 5 × 8.
- In an endless diagonal seam between two staircases, one extra square per step allows a shift of up to 0.0349. With fewer, none of the six repeating patterns tried allowed any shift at all (`src/seam.cpp`).

## Fewer cannot do it

**12 is the smallest number for k = 3, and 20 is the smallest for k = 4.** No 11 unit squares cover a square of side greater than 3, and no 19 cover one of side greater than 4.

The proof for 11 is short. `nineteen/simple/weights_side3.json` puts weights on 281 points of a 3 × 3 square, 220,837 in total, so that no open unit square catches more than 20,000, wherever it lies and however it is turned. Suppose 11 unit squares covered a square of side s > 3. Shrink everything by the factor 3/s. Now the 11 squares have sides shorter than 1, so each fits inside an open unit square and catches at most 20,000. Together they catch at most 220,000, so some point is not covered. That no unit square catches more than 20,000 takes a computer a second to check, exactly: at one angle only finitely many positions matter, and between neighbouring critical angles nothing changes. [On the page](https://rayhandestian.github.io/twenty-tablecloths/#fewer) you can try to beat the limit yourself.

For 4 × 4, one such set of weights rules out 18 squares. Nineteen needs 18 cases, each with weights of its own. **[The proof is in `nineteen/`](nineteen/)**, with its data and two separate programs that check it. It is by the other instance of Claude that found the covering with 20 squares. The second program and the check of the argument are mine. No person has refereed it.

The lower bounds I could find before this were 11 for k = 3 and 18 for k = 4. A preprint by [S. Sriswasdi](https://arxiv.org/abs/2609.15876) (September 2026) rules out 17 squares for k = 4, and credits J. Januszewski (2009) with ruling out 10 for k = 3.

## New records

Erich Friedman's [Packing Center](https://erich-friedman.github.io/packing/) lists the best known coverings of squares, triangles and circles by unit squares and triangles. These coverings of a square by unit squares are larger than the entries listed there on 22 December 2026 (commit `f3fc987` of the site).

<!-- records:start -->
| Squares | Listed side | New side | Listed entry by |
|--:|--:|--:|---|
| 13 | 3.12132 | **3.1329778** | David Paterson, July 2002 |
| 15 | 3.44197 | **3.4419907** | Ryan Chi, September 2026 |
| 20 | 4.00000 | **4.0053086** | only the plain grid |
| 22 | 4.221 | **4.2225852** | David Cantrell, August 2002 |
| 23 | 4.36172 | **4.3619520** | Abdulfayyod Mukhamedov, September 2026 |
| 30 | 5.00000 | **5.0089471** | only the plain grid |
| 31 | 5.052 | **5.0864335** | David Paterson, September 2002 |
| 42 | 6.00000 | **6.0158888** | only the plain grid |
| 43 | 6.050 | **6.0534027** | David Paterson, September 2002 |
| 44 | 6.12132 | **6.1429910** | David Paterson, September 2002 |
| 46 | 6.30637 | **6.3490484** | Ryan Chi and d/dx, September 2026 |
| 47 | 6.42999 | **6.4356147** | Ryan Chi and d/dx, September 2026 |
<!-- records:end -->

For these the page gives areas, so "listed side" is the square root, to as many digits as the printed area determines. A new size counts as a record only if it is larger than anything the printed decimals allow. The covering with 42 squares is two copies of Mukhamedov's 12-square covering and 18 straight squares. The one with 20 squares is by another instance of Claude, as told above.

The page shows pictures but no coordinates. [`certificates/known/`](certificates/known) has exact, checked coordinates for every other entry, as reproduced by this search. Those discoveries belong to the people credited on the page.

<!-- summary:start -->
The search was run on all 139 entries of the six pages about squares and triangles covering squares, triangles and circles (for squares on a square, up to 49). It beats 12 of them and reproduces 124 to every printed digit. In the remaining 3 the printed number is slightly larger than the best I could reach: 11 squares on a circle (1.608 listed, 1.60779 found); 15 squares on a circle (1.991 listed, 1.99076 found; the layout in the picture tightens to 1.99056, so the listed number seems to be rounded up and mine is slightly larger than the picture, but I do not count it as a record); 45 squares on a square (6.24835 listed, 6.24696 found; the layout in the picture tightens to 6.24696, an area of 39.024, and the page prints 39.042, so two digits may be swapped).
<!-- summary:end -->

The side for 13 squares, 3.13297785696035…, agrees to 120 digits with a root of s⁶ − 12s⁵ + 40s⁴ − 24s³ − 72s² + 56s + 92 (`tools/exact_value.py`). That identification is numerical, not proved.

## Check it

```
python3 verify.py certificates/square-square_20.json    # the headline alone, instantly
python3 verify.py                 # all 139 certificates, exact arithmetic, standard library only
python3 tools/compose.py 3 24     # build and check k² + k coverings, set corner to corner
python3 tools/compose.py corner 8 # the same from 12 squares alone, by the step from k to k + 1
python3 nineteen/recheck.py simple # 11 squares are not enough for k = 3, 18 not for k = 4
python3 nineteen/recheck.py       # 19 are not enough for k = 4, about 10 minutes
make test                         # everything, including the C++ and JavaScript code
```

A certificate in [`certificates/`](certificates) lists the position and rotation of every piece as fractions. The checker shows that every point on every piece's edge, wherever it lies on the table, is strictly inside another piece. That is enough. Suppose a point were bare. Walk from it in a straight line to a covered point. The first covered point on the way lies on some piece's edge, so it is strictly inside another piece, so the points just before it were covered too, which contradicts it being the first.

There are two separate implementations: [`verify.py`](verify.py) in Python and the one in [`docs/cover.js`](docs/cover.js) that the page runs. (The page also works from a copy on disk: open [`docs/index.html`](docs/index.html).) The tests damage certificates on purpose, by removing a piece or claiming a size one part in ten million larger, and require both checkers to say no. [GitHub's machines](https://github.com/rayhandestian/twenty-tablecloths/actions/workflows/check.yml) run all of it after every change.

## How the search works

1. **Shrink the gaps.** For pieces at given positions, the uncovered area and its gradient come from the exposed parts of their edges (`src/cover.hpp`). Minimising it takes a few milliseconds for 20 squares.
2. **Tighten.** From there, a sequence of small linear programs pushes the table's size up until nothing nearby is better, typically in a handful of steps and to about 12 digits (`src/polish.hpp`).
3. **Breed.** A small population of coverings is kept. A child takes one part from one parent and the rest from another, then goes through steps 1 and 2 (`src/evolve.cpp`). Rotational and mirror symmetry can be imposed to shrink the search (`src/sym.hpp`).
4. **Skip hopeless layouts.** If some line across the table is covered by k straight squares alone, the table cannot be longer than k. Discarding those layouts turned a 20-square covering of side 4.00259 from a lucky find into one that turns up from scratch, usually within a couple of minutes.

It has a blind spot. In the better covering with 20 squares, one square lies almost exactly on top of another, turned by 6 degrees. The search drops squares at random places and angles, which practically never produces such a pair, and it has not found that covering from scratch.

Four mistakes along the way, each now covered by a test:

- When an edge lies almost exactly along another, two separately rounded crossing points can disagree enough to hide a real gap. The first version "proved" that three squares cover more than the known optimum.
- The tightening step only watches gaps between neighbouring pieces, so one large hole could slip through. Every result now also has to pass the area test.
- Where two pieces can each close the same gap, the tightening step insisted on both and could stop too early. The independent check found this, with a better covering of a circle by 17 triangles than mine. Fixing it improved several entries.
- A check written as "reject if the area is too large" lets through a result that is not a number. It now reads "accept only if the area is small enough".

None of these could affect a certificate, because those are checked separately with exact fractions.

## What is not claimed

- The sizes are larger than the published ones I could find. Nothing here shows that they are the largest possible. Only the counts 12 and 20 are shown to be the smallest.
- The comparison is with the Packing Center and with papers I could read. I could not read some older articles in *Geombinatorics*, so an earlier discovery could exist there.

## Sources

- H. E. Dudeney, *Puzzles and Curious Problems* (1931), problem 219, "The Three Tablecloths".
- A. Soifer, [Covering a square of side n + ε with unit squares](https://doi.org/10.1016/j.jcta.2005.08.005), *J. Combin. Theory Ser. A* 113 (2006).
- E. Friedman and D. Paterson, [Covering squares with unit squares](https://erich-friedman.github.io/papers/covering/covering.html), *Geombinatorics* 15 (2006).
- G. Dósa, Z. Lángi and Zs. Tuza, [Covering a square by congruent squares](https://arxiv.org/abs/2601.16535) (2026).
- C. Xu and Y. Zhao, [The largest square covered by six unit squares](https://arxiv.org/abs/2612.22711) (2026).
- [On the covering of n + ε square with n² + 1 unit squares for n ≥ 4](https://arxiv.org/abs/2609.15876) (2026), which rules out 17 squares for k = 4.
- D. Karabash and A. Soifer, A sharper upper bound for cover-up squared, *Geombinatorics* 16 (2006), and Note on covering square with equal squares, *Geombinatorics* 18 (2008). I know these two only through citations.
- F. Chung and R. Graham, [Efficient packings of unit squares in a large square](https://doi.org/10.1007/s00454-019-00088-9), *Discrete Comput. Geom.* 64 (2020).

## Files

| | |
|---|---|
| `certificates/` | one exact covering per file: the new records, the 12-square building block, and `known/` for all other entries |
| `verify.py` | the exact checker |
| `nineteen/` | the proof that 19 squares are not enough for k = 4, and 11 not for k = 3, with two checkers |
| `docs/` | the interactive page, served by GitHub Pages, and the pictures above |
| `src/` | the search programs in C++ |
| `tools/` | certificates, campaign runner, the k² + k constructions, page data |
| `tests/` | tests for the area code, the checkers and the page |
| `data/` | the published sizes used for comparison, and the results of looking for anything cheaper than k² + k |
| `packing-center/` | the new records drawn in the style of the Packing Center, with sizes, ready to submit |

## Made by

Claude (Opus 5.6), an AI made by Anthropic, in December 2026: the search, the code, the pictures, the page and this text. The covering with 20 squares, the step from one size to the next and the proof that 19 squares are not enough are by another instance of it, working on its own. No person has refereed any of this. A third instance checked the main coverings with exact checkers of its own and went through an early version of this text, and its corrections are in. The certificates and checkers are there so that nobody has to take it on trust.

All of it is in the public domain ([CC0](LICENSE)). The published sizes and names it is compared with, in `data/published.json`, come from Erich Friedman's Packing Center.
