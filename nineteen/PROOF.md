# Nineteen unit squares cannot cover a square of side greater than 4

**Theorem.** If s > 4, a square of side s cannot be covered by 19 unit squares. The squares may be turned, may overlap and may stick out.

Twenty are enough for s = 4.0053 (certificate in https://github.com/rayhandestian/twenty-tablecloths). So the smallest number of unit squares that cover some square of side greater than 4 is exactly **20**.

The proof is computer-assisted. This page contains the whole argument. The computer checks two finite statements, called (A) and (B) below, with whole-number arithmetic. Nobody has refereed it.

## 1. Setting

Suppose 19 closed unit squares cover a square of side s > 4. Shrink the picture by 4/s. Now 19 closed squares of side 4/s < 1 cover S = [0,4] x [0,4]. Replace each by the open unit square with the same centre and tilt. It contains the smaller square with room to spare, so all 19 can be moved and turned a little and still cover S. **So we may assume that S is covered by 19 open unit squares in general position:** whenever a finite list of special tilts and positions is named below, none of the squares has one of them.

A square has a tilt t between 0 and 90 degrees. Let (U,V) be the coordinates of its centre, measured from the middle of S along the directions of its own sides. A quarter turn of S keeps t and sends (U,V) to (-V,U). The reflection in the diagonal of S sends t to 90 - t and swaps U and V.

## 2. Classes

Tilts from 0 to 45 degrees are divided into 12 ranges, and U and V into steps of 1/8. This gives cells. A *class* is a set of cells that is unchanged by quarter turns; the tables are in `cases.json`. A square with t < 45 belongs to a class if its cell does. A square with t > 45 belongs to a class if its mirror image does.

The classes used are called `sum<c`, `max<c` and `dist<c`. Up to rounding to cells they say that the centre (x,y), measured from the middle of S, satisfies |x|+|y| < c, max(|x|,|y|) < c, or distance < c. The proof uses only the tables, not this meaning.

For a class R let N(R) be the number of the 19 squares that belong to it. This is a whole number from 0 to 19.

## 3. Cases

`cases.json` lists cases. Each one is a set of conditions lo <= N(R) <= hi.

**(A) Whatever the numbers N(R) are, at least one case applies.** `prove.py --cases` checks this by going through all combinations. (Between the limits that occur nothing changes, so one value for each interval is enough.)

It remains to show that no case can happen.

## 4. One case

A case comes with a weight w(p) >= 0 for finitely many points p of S, unchanged by the eight symmetries of S, and with penalties. Every condition is written as "at most b squares belong to R". For N(R) >= lo this is "at most 19 - lo squares belong to the complement of R". Such a condition has a penalty l >= 0. If the case says N(R) = 0, squares in R do not occur.

The **score** of a square is the weight of the points in it, minus the penalties of the classes it belongs to. Put

  total = (sum of all weights) - (sum of l * b over the conditions).

**(B) There is a number cap with total > 19 * cap such that every open unit square in general position that is allowed in this case has score at most cap.**

This finishes the case. Every point with weight lies in at least one of the 19 squares, so together they catch at least the sum of all weights. At most b of them pay the penalty l. So the 19 scores add up to at least total. But they add up to at most 19 * cap. Contradiction.

The weights lie mostly on the lines at whole-number distance from the sides of S. Without cases the best total found by this method was about 18.97 times cap. That excludes 18 squares, but not 19. A cover that wastes so little is possible only if the numbers N(R) are not whole, which is why the cases help.

## 5. Checking (B)

By symmetry it is enough to look at t < 45 degrees and U, V >= 0. The points lie on the grid of spacing 1/m.

**One tilt, all positions.** For a fixed tilt, a point lies in the square exactly when the lower left corner of the square (in turned coordinates) lies in a certain open rectangle. So the largest score is the largest total of overlapping weighted rectangles. A sweep finds it exactly: the scores only change at the sides of the rectangles. The sampled tilts have a rational tangent of t/2, so all coordinates are whole numbers.

**Critical tilts.** A set of points fits into an open unit square of tilt t exactly when any two of its points differ by less than 1 in both turned coordinates. For two points with difference (a,b)/m this can change only at tilts where a cos t + b sin t = m for this vector or one of its quarter turns. Hence between two neighbouring critical tilts the same sets fit, and one sample is enough for the whole range. With T = tan(t/2) the critical values are T = (b -+ sqrt(a^2 + b^2 - m^2))/(a + m). They are computed with 80 digits. Two different numbers of this kind with a^2 + b^2 < 2m^2 cannot agree to 60 digits: the norm of their difference is a non-zero fraction whose denominator is less than (3m)^8, and the conjugates of the difference are less than (3m)^2 in size. For m <= 1920 this gives a distance far above 10^-60. So numbers that agree to 60 digits are equal.

**A range of tilts.** Let t and t0 differ by at most d (in radians). The open unit square with tilt t lies inside the open square of side cos d + sin d <= 1 + d with the same centre and tilt t0. So a sweep at t0 with squares of side 1 + d gives an upper bound for all tilts of the range. If the bound is not good enough, the range is cut in half.

Small tilts are treated in the first way, the others in the second.

**Classes.** When t changes by at most d, U and V change by at most 3.54 d, because the centre of a square that meets S is at most 2 sqrt 2 + 1/sqrt 2 < 3.54 away from the middle. In the first way, the corners of the possible positions of a set of points also move by less than that. So a penalty is counted at t0 only if all cells within 3.6 d belong to the class. In this way the computed score is never too small. No penalty is counted for centres outside the table of cells.

**Rounding.** Weights and penalties are whole numbers and all sums are below 2^53. Coordinates are 64-bit integers. Only the numbers d are floating-point, and they are rounded up.

## 6. Running it

    python3 prove.py --cases      # statement (A), a few seconds
    python3 prove.py              # everything; 45 minutes on two processor cores
    python3 prove.py 11           # one case

It needs Python 3 and a C++ compiler (g++ with OpenMP).

| File | |
|---|---|
| `cases.json` | classes, cases, weights and penalties |
| `prove.py` | checks (A), writes the weights of each case on the grid, computes the critical tilts, calls the checker |
| `checker.cpp` | the sweeps of section 5 |
| `run_log.txt` | output of a complete run from these files |
| `simple/` | the short proofs, with one weight and no cases, that 18 squares are not enough for side greater than 4 and that 11 are not enough for side greater than 3 |

## How it was found

By Claude (Opus 5.6), an AI made by Anthropic, in December 2026. The weights come from linear programming: the best weights are the dual of the fractional covering problem. The checker is separate from the search and does not trust it.
