// Both sweeps, the one in recheck.cpp and the one in checker.cpp, against a slow and obvious
// calculation on small random problems: random points and weights, random classes and penalties.
//   g++ -O2 -march=native -std=c++17 -fopenmp -pthread -w -o test_sweeps test_sweeps.cpp && ./test_sweeps
#include <omp.h>
#define RECHECK_LIBRARY
#include "recheck.cpp"
#include <random>
namespace first {
#define main unused_main
#include "checker.cpp"
#undef main
}
// One corner in the middle of every rectangle that the event lines cut out, squares of side `big`.
// A penalty is charged where every cell within `mr` of the centre is in the class.
static I slowly(I p, I q, long double big, long double mr) {
  long double c = (q * q - p * p) / (long double)(q * q + p * p), s = 2 * p * q / (long double)(q * q + p * p); std::vector<long double> U, V, eu, ev;
  for (auto &z : P) { U.push_back((c * z.x + s * z.y) / unit); V.push_back((c * z.y - s * z.x) / unit); for (int e = 0; e < 2; e++) { eu.push_back(U.back() - e * big); ev.push_back(V.back() - e * big); } }
  if (!K.empty()) for (int j = 0; j <= cells; j++) for (int h = -1; h < 2; h++) { eu.push_back((j - 22) / 8.0L - big / 2 + h * mr); ev.push_back(eu.back()); }
  std::sort(eu.begin(), eu.end()); std::sort(ev.begin(), ev.end()); I best = 0; const long double tiny = 1e-13L, low = -big / 2 - mr;
  for (size_t i = 0; i + 1 < eu.size(); i++) if (eu[i + 1] - eu[i] > tiny) for (size_t j = 0; j + 1 < ev.size(); j++) if (ev[j + 1] - ev[j] > tiny) {
    long double x = (eu[i] + eu[i + 1]) / 2, y = (ev[j] + ev[j + 1]) / 2; if (x < low || y < low) continue;        // the other quarters are images
    I t = 0; for (size_t z = 0; z < P.size(); z++) if (U[z] > x && U[z] < x + big && V[z] > y && V[z] < y + big) t += P[z].w;
    if (t <= best) continue;
    for (auto &k : K) { bool all = true; for (int e = -1; e < 2; e += 2) for (int f = -1; f < 2; f += 2) { int a = (int)std::floor((x + big / 2 + e * mr) * 8) + 22, b = (int)std::floor((y + big / 2 + f * mr) * 8) + 22; all = all && a >= 0 && a < cells && b >= 0 && b < cells && k.in[a * cells + b]; } if (all) t -= k.penalty; }
    best = std::max(best, t);
  }
  return best;
}
int main(int argc, char **argv) {
  std::mt19937_64 g(argc > 1 ? atoi(argv[1]) : 1); auto R = [&](int a, int b) { return (int)(g() % (uint64_t)(b - a + 1)) + a; };
  long tests = 0, equal = 0, same = 0, low1 = 0, low2 = 0; cells = 44; perUnit = 8; ranges = 1;
  for (int round = 0; round < 4000; round++) {
    int m = R(2, 9), side = 4 * m, n = R(1, 45); unit = 2 * m; P.clear(); K.clear();
    for (int i = 0; i < n; i++) {                                  // points of the grid with their quarter turns
      int x = 2 * R(0, side) - side, y = 2 * R(0, side) - side; I w = R(1, 1000);
      for (int k = 0; k < 4; k++) { bool seen = false; for (auto &p : P) seen |= p.x == x && p.y == y; if (!seen) P.push_back({x, y, w}); int z = x; x = -y; y = z; }
    }
    for (int c = R(0, 3); c > 0; c--) {
      Class k; k.penalty = R(1, 1500); k.in.assign(cells * cells, 0); double d = R(1, 25) / 8.0; int kind = R(0, 2);
      for (int a = 0; a < cells; a++) for (int b = 0; b < cells; b++) { double x = fabs(a + .5 - 22) / 8, y = fabs(b + .5 - 22) / 8; k.in[a * cells + b] = (kind == 0 ? x + y : kind == 1 ? std::max(x, y) : hypot(x, y)) < d; }
      if (R(0, 1)) for (auto &z : k.in) z = !z;
      K.push_back(k);
    }
    I q = R(5, 400), p = R(1, (int)(q * 0.414)); if (p * 1000 > q * 414) continue;
    double grow = R(0, 2) ? 0 : R(1, 50) / 1000.0, margin = R(0, 1) ? 0 : R(1, 40) / 1000.0;
    Sweeper S; I mine = S.heaviest(p, q, grow, margin, 0);
    first::m2 = 2 * m; first::K = side; first::nb = 1; first::gn = cells; first::gu = perUnit; first::B.clear(); first::runs.clear(); first::X.clear(); first::Y.clear(); first::Wt.clear();
    for (auto &k : K) { first::Cls c; c.w = -(double)k.penalty; c.M = k.in; first::B.push_back(c); }
    for (auto &z : P) { first::X.push_back(z.x); first::Y.push_back(z.y); first::Wt.push_back(z.w); }
    first::makeruns(); double theirs = first::sweep(p, q, grow, margin, 0);
    I sd = (q * q + p * p) * unit; auto rounded = [&](double t) { return Sweeper::roundUp(t * (double)sd) / (long double)sd; };
    I exact = slowly(p, q, 1 + (long double)grow, margin), cautious = slowly(p, q, 1 + (grow > 0 ? rounded(grow) : 0), rounded(margin));
    tests++; equal += mine == cautious; low1 += theirs < exact; low2 += mine < exact; same += theirs == exact;
  }
  printf("%ld random problems. recheck.cpp: equal to the slow calculation with its rounding %ld times, below the exact value %ld times. checker.cpp: equal to the exact value %ld times, below it %ld times.\n", tests, equal, low2, same, low1);
  return equal != tests || low1 || low2;
}
