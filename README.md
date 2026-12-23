# Twenty tablecloths

![Three coverings drawn as gingham tablecloths: 12 cloths on a table 3.0158 wide, 20 on one 4.0025 wide and 30 on one 5.0089 wide](docs/hero.png)

**Twenty 1 × 1 squares can cover a square bigger than 4 × 4.** The best published answer was 21.

The squares may overlap, turn, and stick out over the edge. The gain is thin: with cloths one metre wide, the table is about 2.6 millimetres longer than four metres. It is proved with exact fractions, and you can check the proof yourself in under a second.

Open [`docs/index.html`](docs/index.html) in a browser to drag the cloths around, watch them settle, and run the proofs.

## The result

Let Π(k) be the fewest unit squares that can cover a square of side a little more than k.

| k | Best known before | Now | Covers a square of side | |
|--:|--:|--:|--:|---|
| 1 | 3 | 3 | 1.27201 | cannot be improved |
| 2 | 7 | 7 | 2.20710 | cannot be improved ([Xu and Zhao, December 2026](https://arxiv.org/abs/2612.22711)) |
| 3 | 12 | 12 | 3.01588 | Abdulfayyod Mukhamedov, listed September 2026 |
| 4 | 21 | **20** | 4.00259 | new |
| 5 | 31 | **30** | 5.00894 | new |
| 6 and up | k² + k + 1 | **k² + k** | more than k | new for small and medium k, see below |

Sizes on this page are cut off after the last digit shown, never rounded up.

**For every k ≥ 3, k² + k unit squares can cover a square of side greater than k.**

*Proof.* Say a covering of a square of side a + ε uses a² + d(a) squares, and one of side b + ε uses b² + d(b). Put the first in the lower left corner of a square of side a + b + ε and the second in the upper right corner. What is left is two a × b rectangles, which plain grids of 2ab squares fill exactly. In total that is (a + b)² + d(a) + d(b) squares. The coverings with 12, 20 and 30 squares give d(3) = 3, d(4) = 4 and d(5) = 5. Every k ≥ 3 is a sum of 3s, 4s and 5s, so d(k) ≤ k. ∎

`tools/compose.py` builds these coverings and checks them exactly, for example 600 squares for k = 24.

For large k this is not the best bound. According to the [Open Problem Garden](https://garden.irmacs.sfu.ca/op/covering_a_square_with_unit_squares), an earlier construction already beats k² + k + 1 at k = 46, 48 and from 50 up, and the known growth of the extra squares is much slower than k (Karabash and Soifer; Chung and Graham). As far as I can find, k² + k is new for k from 4 to 45, and for 47 and 49. (For k = 6 and 7 it already follows from the 12-square covering, though I have not seen it stated.)

**Why stop at k² + k?** I looked for something cheaper and did not find it. That is evidence, not proof:

- The best coverings found with 11, 19, 29 and 41 squares that do not just repeat the plain grid stay below 3, 4, 5 and 6.
- The blocks on the diagonal could also be rectangles a little larger than a × b. Two of those would improve the theorem if one needed fewer than (a + b)/2 extra squares. None did among the 14 shapes tried, from 1 × 2 up to 5 × 8 and 4 × 9.
- In an endless diagonal seam between two staircases, one extra square per step allows a shift of up to 0.0349. With fewer, no positive shift was found for the repeating patterns tried (`src/seam.cpp`).

## New records

Erich Friedman's [Packing Center](https://erich-friedman.github.io/packing/) lists the best known coverings of squares, triangles and circles by unit squares and triangles. These are larger than the entries listed there on 22 December 2026 (commit `f3fc987` of the site).

<!-- records:start -->
| Pieces | Covering a | Listed | New side or radius | Listed entry by |
|---|---|--:|--:|---|
| 13 squares | square | 3.12132 | **3.1329778** | David Paterson, July 2002 |
| 15 squares | square | 3.44197 | **3.4419907** | Ryan Chi, September 2026 |
| 20 squares | square | 4.00000 | **4.0025928** | only the plain grid |
| 22 squares | square | 4.22149 | **4.2225852** | David Cantrell, August 2002 |
| 23 squares | square | 4.36172 | **4.3619520** | Abdulfayyod Mukhamedov, September 2026 |
| 30 squares | square | 5.00000 | **5.0089471** | only the plain grid |
| 31 squares | square | 5.05242 | **5.0864335** | David Paterson, September 2002 |
| 42 squares | square | 6.00000 | **6.0158888** | only the plain grid |
| 43 squares | square | 6.05045 | **6.0531870** | David Paterson, September 2002 |
| 44 squares | square | 6.12132 | **6.1429910** | David Paterson, September 2002 |
| 46 squares | square | 6.30637 | **6.3490078** | Ryan Chi and d/dx, September 2026 |
| 47 squares | square | 6.42999 | **6.4309694** | Ryan Chi and d/dx, September 2026 |
<!-- records:end -->

"Listed" is the page's value. Where the page prints only some decimals, a new size counts as a record only if it is larger than anything those decimals allow.

The page shows pictures but no coordinates. [`certificates/known/`](certificates/known) has exact, checked coordinates for every other entry, as reproduced by this search. Those discoveries belong to the people credited on the page.

The search was run on all 139 entries of the six pages about squares and triangles covering squares, triangles and circles (for squares covering squares, up to 49). It beats the ones above and reproduces 123 others to every printed digit. In the remaining four the printed number is slightly larger than the best value I can reach, and the pictured layout gives my value when it is tightened. They look like slips on the page: 11 squares on a circle (printed 1.608, found 1.60779), 15 squares on a circle (1.991, found 1.99076) and 17 triangles on a circle (1.434, found 1.43380) appear to be rounded up, and 45 squares on a square (area 39.042, found 39.0245) appears to have two digits swapped.

The side for 13 squares, 3.13297785696035…, agrees to 120 digits with a root of s⁶ − 12s⁵ + 40s⁴ − 24s³ − 72s² + 56s + 92 (`tools/exact_value.py`). That identification is numerical, not proved.

## Check it

```
python3 verify.py                 # all 139 certificates, exact arithmetic, standard library only
python3 tools/compose.py 3 24     # build and check k² + k coverings
make test                         # everything, including the C++ and JavaScript code
```

A certificate in [`certificates/`](certificates) lists the position and rotation of every piece as fractions. The checker shows that every point on every piece's edge, wherever it lies on the table, is strictly inside another piece. That is enough. Suppose a point were bare. Walk from it in a straight line to a covered point. The first covered point on the way lies on some piece's edge, so it is strictly inside another piece, so the points just before it were covered too, which contradicts it being the first.

There are two separate implementations: [`verify.py`](verify.py) in Python and the one in [`docs/cover.js`](docs/cover.js) that the page runs. The tests also damage certificates on purpose, by removing a piece or claiming a size one part in ten million larger, and require both checkers to say no.

## How the search works

1. **Shrink the gaps.** For pieces at given positions, the uncovered area and its gradient come from the exposed parts of their edges (`src/cover.hpp`). Minimising it takes a few milliseconds for 20 squares.
2. **Tighten.** From there, a sequence of small linear programs pushes the table's size up to a true local optimum, typically in a handful of steps and to about 12 digits (`src/polish.hpp`).
3. **Breed.** A small population of coverings is kept. A child takes one part from one parent and the rest from another, then goes through steps 1 and 2 (`src/evolve.cpp`). Rotational and mirror symmetry can be imposed to shrink the search (`src/sym.hpp`).
4. **Skip hopeless layouts.** If some line across the table is covered by k straight squares alone, the table cannot be longer than k. Discarding those layouts brought the 20-square covering from a lucky find to one that appears from scratch in seconds.

Two bugs along the way produced coverings that were too good to be true, and both are now covered by tests. When an edge lies almost exactly along another, two separately rounded crossing points can disagree enough to hide a real gap. And the tightening step only watches gaps between neighbouring pieces, so one large hole could slip through. Reproducing known optimal values, and never beating them, is what exposed both.

## What is not claimed

- These coverings are better than the published ones I could find. Nothing here shows that they are the best possible.
- The comparison is with the Packing Center and with papers I could read. I could not read some older articles in *Geombinatorics*, so an earlier discovery could exist there.
- The search, code and text were made by Claude (Opus 5.6), an AI model by Anthropic, in December 2026. No one has refereed them. The certificates are there so that nobody has to take it on trust.

## Sources

- H. E. Dudeney, *Puzzles and Curious Problems* (1931), problem 219, "The Three Tablecloths".
- A. Soifer, [Covering a square of side n + ε with unit squares](https://doi.org/10.1016/j.jcta.2005.08.005), *J. Combin. Theory Ser. A* 113 (2006).
- E. Friedman and D. Paterson, [Covering squares with unit squares](https://erich-friedman.github.io/papers/covering/covering.html), *Geombinatorics* 15 (2006).
- G. Dósa, Z. Lángi and Zs. Tuza, [Covering a square by congruent squares](https://arxiv.org/abs/2601.16535) (2026).
- C. Xu and Y. Zhao, [The largest square covered by six unit squares](https://arxiv.org/abs/2612.22711) (2026).
- [On the covering of n + ε square with n² + 1 unit squares for n ≥ 4](https://arxiv.org/abs/2609.15876) (2026), which rules out 17 squares for k = 4.
- F. Chung and R. Graham, [Efficient packings of unit squares in a large square](https://doi.org/10.1007/s00454-019-00088-9), *Discrete Comput. Geom.* 64 (2020).

## Files

| | |
|---|---|
| `certificates/` | one exact covering per file: the new records, the 12-square building block, and `known/` for all other entries |
| `verify.py` | the exact checker |
| `docs/` | the interactive page (works from disk, or with GitHub Pages set to the `docs` folder) |
| `src/` | the search programs in C++ |
| `tools/` | certificates, campaign runner, the k² + k construction, page data |
| `tests/` | tests for the area code, the checkers and the page |
| `data/published.json` | the published sizes used for comparison |
| `packing-center/` | the new records drawn in the style of the Packing Center, with sizes, ready to submit |
