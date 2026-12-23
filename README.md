# Twenty tablecloths

[![Check the coverings](https://github.com/rayhandestian/twenty-tablecloths/actions/workflows/check.yml/badge.svg)](https://github.com/rayhandestian/twenty-tablecloths/actions/workflows/check.yml)

![Three coverings drawn as gingham tablecloths: 12 cloths on a table 3.0158 wide, 20 on one 4.0025 wide and 30 on one 5.0089 wide](docs/hero.png)

**Twenty 1 × 1 squares can cover a square bigger than 4 × 4.** The best published answer was 21.

The squares may overlap, turn, and stick out over the edge. The gain is thin: with cloths one metre wide, the table is about 2.6 millimetres longer than four metres. It is proved with exact fractions, and you can check the proof yourself in under a second.

<p align="center"><img src="docs/settle.gif" width="480" alt="Twenty cloths thrown on a dark table slide around to close the gaps, get stuck with 1.2 percent of the table bare, then move to the arrangement that covers it completely"></p>

**[Open the interactive page](https://rayhandestian.github.io/twenty-tablecloths/)** to drag the cloths around, watch them settle, and run the proofs in your browser. It also works from a copy on disk: open [`docs/index.html`](docs/index.html).

## The result

Let Π(k) be the fewest unit squares that can cover a square of side a little more than k.

| k | Best known before | Now | Covers a square of side | |
|--:|--:|--:|--:|---|
| 1 | 3 | 3 | 1.27201 | the count cannot be lower |
| 2 | 7 | 7 | 2.20710 | the count cannot be lower ([Xu and Zhao, December 2026](https://arxiv.org/abs/2612.22711)) |
| 3 | 12 | 12 | 3.01588 | Abdulfayyod Mukhamedov, listed September 2026 |
| 4 | 21 | **20** | 4.00259 | new |
| 5 | 31 | **30** | 5.00894 | new |
| 6 and up | k² + k + 1, less for some k ≥ 46 | **k² + k** | more than k | see below |

Sizes on this page are cut off after the last digit shown, never rounded up.

**For every k ≥ 3, k² + k unit squares can cover a square of side greater than k.**

*Proof.* Suppose A squares cover a square of side a + ε, and B squares cover one of side b + ε, for the same small ε > 0. Take a square of side a + b + ε. Put the first covering in its lower left corner and the second in its upper right corner. What is left is two a × b rectangles, which plain grids of 2ab squares fill exactly. So A + B + 2ab squares are enough. Written as A = a² + d(a) and B = b² + d(b), the total is (a + b)² + d(a) + d(b): the extra squares simply add up. The coverings with 12, 20 and 30 squares have d(3) = 3, d(4) = 4 and d(5) = 5, and all three work for ε = 0.0025. Every k ≥ 3 is a sum of 3s, 4s and 5s, so k² + k squares are enough. ∎

`tools/compose.py` builds these coverings and checks them exactly, for example 600 squares for k = 24.

**How much of this is new?** The coverings with 20 and 30 squares are, as far as I can find. The 12-square covering is not mine. On its own it already gives k² + k for every k ≥ 3 except 4, 5, 8 and 11, using the construction above and Friedman and Paterson's rule that two copies each of coverings for sides s and t cover side s + t. I have not seen that stated anywhere. The new coverings fill the four gaps.

For large k there are better bounds. According to the [Open Problem Garden](https://garden.irmacs.sfu.ca/op/covering_a_square_with_unit_squares), an earlier construction beats k² + k + 1 at k = 46, 48 and from 50 up. Xu and Zhao summarise how the known number of extra squares grows for large k: order k^(7/11) by Karabash and Soifer, and k^(3/5) by adapting a packing construction of Chung and Graham.

**Why stop at k² + k?** I looked for something cheaper and did not find it. That is evidence, not proof. The numbers are in `data/limits.json`, made by `tools/limits.py`:

- With one square less, 11, 19, 29 and 41 squares, the best layouts found that could in principle beat a whole number reach only 2.92, 3.93, 4.93 and 5.93. (The last two were searched with half-turn symmetry only.)
- The blocks on the diagonal could also be rectangles a little larger than a × b. Two of those would improve the theorem if one needed fewer than (a + b)/2 extra squares. None did among the 13 shapes tried, from 1 × 2 up to 4 × 9 and 5 × 8.
- In an endless diagonal seam between two staircases, one extra square per step allows a shift of up to 0.0349. With fewer, none of the six repeating patterns tried allowed any shift at all (`src/seam.cpp`).

## New records

Erich Friedman's [Packing Center](https://erich-friedman.github.io/packing/) lists the best known coverings of squares, triangles and circles by unit squares and triangles. These are larger than the entries listed there on 22 December 2026 (commit `f3fc987` of the site).

<!-- records:start -->
| Pieces | Covering a | Listed | New side or radius | Listed entry by |
|---|---|--:|--:|---|
| 13 squares | square | 3.12132 | **3.1329778** | David Paterson, July 2002 |
| 15 squares | square | 3.44197 | **3.4419907** | Ryan Chi, September 2026 |
| 20 squares | square | 4.00000 | **4.0025928** | only the plain grid |
| 22 squares | square | 4.221 | **4.2225852** | David Cantrell, August 2002 |
| 23 squares | square | 4.36172 | **4.3619520** | Abdulfayyod Mukhamedov, September 2026 |
| 30 squares | square | 5.00000 | **5.0089471** | only the plain grid |
| 31 squares | square | 5.052 | **5.0864335** | David Paterson, September 2002 |
| 42 squares | square | 6.00000 | **6.0158888** | only the plain grid |
| 43 squares | square | 6.050 | **6.0534027** | David Paterson, September 2002 |
| 44 squares | square | 6.12132 | **6.1429910** | David Paterson, September 2002 |
| 46 squares | square | 6.30637 | **6.3490484** | Ryan Chi and d/dx, September 2026 |
| 47 squares | square | 6.42999 | **6.4356147** | Ryan Chi and d/dx, September 2026 |
<!-- records:end -->

The page lists areas for squares covering squares; "Listed" here is the side, to as many digits as the page determines. A new size counts as a record only if it is larger than anything the printed decimals allow. The covering with 42 squares is two copies of Mukhamedov's 12-square covering and 18 straight squares.

The page shows pictures but no coordinates. [`certificates/known/`](certificates/known) has exact, checked coordinates for every other entry, as reproduced by this search. Those discoveries belong to the people credited on the page.

<!-- summary:start -->
The search was run on all 139 entries of the six pages about squares and triangles covering squares, triangles and circles (for squares on a square, up to 49). It beats 12 of them and reproduces 124 to every printed digit. In the remaining 3 the printed number is slightly larger than the best I could reach: 11 squares on a circle (1.608 listed, 1.60779 found); 15 squares on a circle (1.991 listed, 1.99076 found; the layout in the picture tightens to 1.99056, so the listed number seems to be rounded up and mine is slightly larger than the picture, but I do not count it as a record); 45 squares on a square (6.24835 listed, 6.24696 found; the layout in the picture tightens to 6.24696, an area of 39.024, and the page prints 39.042, so two digits may be swapped).
<!-- summary:end -->

The side for 13 squares, 3.13297785696035…, agrees to 120 digits with a root of s⁶ − 12s⁵ + 40s⁴ − 24s³ − 72s² + 56s + 92 (`tools/exact_value.py`). That identification is numerical, not proved.

## Check it

```
python3 verify.py certificates/square-square_20.json    # the headline alone, instantly
python3 verify.py                 # all 139 certificates, exact arithmetic, standard library only
python3 tools/compose.py 3 24     # build and check k² + k coverings
make test                         # everything, including the C++ and JavaScript code
```

A certificate in [`certificates/`](certificates) lists the position and rotation of every piece as fractions. The checker shows that every point on every piece's edge, wherever it lies on the table, is strictly inside another piece. That is enough. Suppose a point were bare. Walk from it in a straight line to a covered point. The first covered point on the way lies on some piece's edge, so it is strictly inside another piece, so the points just before it were covered too, which contradicts it being the first.

There are two separate implementations: [`verify.py`](verify.py) in Python and the one in [`docs/cover.js`](docs/cover.js) that the page runs. The tests also damage certificates on purpose, by removing a piece or claiming a size one part in ten million larger, and require both checkers to say no.

## How the search works

1. **Shrink the gaps.** For pieces at given positions, the uncovered area and its gradient come from the exposed parts of their edges (`src/cover.hpp`). Minimising it takes a few milliseconds for 20 squares.
2. **Tighten.** From there, a sequence of small linear programs pushes the table's size up until nothing nearby is better, typically in a handful of steps and to about 12 digits (`src/polish.hpp`).
3. **Breed.** A small population of coverings is kept. A child takes one part from one parent and the rest from another, then goes through steps 1 and 2 (`src/evolve.cpp`). Rotational and mirror symmetry can be imposed to shrink the search (`src/sym.hpp`).
4. **Skip hopeless layouts.** If some line across the table is covered by k straight squares alone, the table cannot be longer than k. Discarding those layouts turned the 20-square covering from a lucky find into one that turns up from scratch, usually within a couple of minutes.

Four mistakes along the way, each now covered by a test:

- When an edge lies almost exactly along another, two separately rounded crossing points can disagree enough to hide a real gap. The first version "proved" that three squares cover more than the known optimum.
- The tightening step only watches gaps between neighbouring pieces, so one large hole could slip through. Every result now also has to pass the area test.
- Where two pieces can each close the same gap, the tightening step insisted on both and could stop too early. The independent check found this, with a better covering of a circle by 17 triangles than mine. Fixing it improved several entries.
- A check written as "reject if the area is too large" lets through a result that is not a number. It now reads "accept only if the area is small enough".

None of these could affect a certificate, because those are checked separately with exact fractions.

## What is not claimed

- These coverings are better than the published ones I could find. Nothing here shows that they are the best possible.
- The comparison is with the Packing Center and with papers I could read. I could not read some older articles in *Geombinatorics*, so an earlier discovery could exist there.
- The search, code and text were made by Claude (Opus 5.6), an AI model by Anthropic, in December 2026. A second AI agent checked the main coverings with exact checkers of its own and went through this text, and its corrections are in. No person has refereed them. The certificates are there so that nobody has to take it on trust.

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
| `docs/` | the interactive page, served by GitHub Pages, and the pictures above |
| `src/` | the search programs in C++ |
| `tools/` | certificates, campaign runner, the k² + k construction, page data |
| `tests/` | tests for the area code, the checkers and the page |
| `data/` | the published sizes used for comparison, and the results of looking for anything cheaper than k² + k |
| `packing-center/` | the new records drawn in the style of the Packing Center, with sizes, ready to submit |
