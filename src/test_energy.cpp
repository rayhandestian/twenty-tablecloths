// Checks the uncovered-area energy against Monte Carlo and its gradient against finite differences.
#include "cover.hpp"
#include <chrono>

template <int M> int run(Kind kind, int n, D size, uint64_t seed, const char *name) {
  Rng r(seed);
  Cover<M> c(n, Container(kind, size));
  std::vector<D> x(3 * n), g(3 * n);
  int bad = 0;
  D worstG = 0, worstA = 0;
  for (int rep = 0; rep < 20; rep++) {
    for (int i = 0; i < n; i++) { c.K.sample(r, x[3 * i], x[3 * i + 1]); x[3 * i + 2] = r.u(0, 2 * PI); }
    D E = c.eval(x.data(), g.data());
    // Monte Carlo area
    int S = 200000, hit = 0;
    D Rr = c.K.circumradius();
    for (int s = 0; s < S; s++) {
      D a = r.u(-Rr, Rr), b = r.u(-Rr, Rr);
      if (c.K.inside(a, b) && !c.covered(x.data(), a, b)) hit++;
    }
    D box = 4 * Rr * Rr, p = (D)hit / S, mc = p * box, se = box * std::sqrt(p * (1 - p) / S) + 1e-9;
    worstA = std::max(worstA, std::fabs(mc - E) / se);
    if (std::fabs(mc - E) > 5 * se) bad++;
    // gradient
    for (int k = 0; k < 3 * n; k++) {
      D e = 1e-6, s = x[k];
      x[k] = s + e; D a = c.eval(x.data(), nullptr);
      x[k] = s - e; D b = c.eval(x.data(), nullptr);
      x[k] = s;
      D err = std::fabs((a - b) / (2 * e) - g[k]);
      worstG = std::max(worstG, err);
      if (err > 1e-4) bad++;
    }
  }
  auto t0 = std::chrono::steady_clock::now();
  D acc = 0;
  for (int k = 0; k < 20000; k++) { x[k % (3 * n)] += 1e-9; acc += c.eval(x.data(), g.data()); }
  D us = std::chrono::duration<D>(std::chrono::steady_clock::now() - t0).count() / 20000 * 1e6;
  std::printf("%-22s n=%2d  area off by at most %.2f sigma, gradient error %.1e, %.1f us/eval  %s\n", name, n, worstA, worstG, us, bad ? "FAIL" : "ok");
  return bad;
}

int main() {
  int bad = 0;
  bad += run<4>(SQUARE, 7, 2.2, 1, "squares in square");
  bad += run<4>(SQUARE, 20, 4.05, 2, "squares in square");
  bad += run<4>(TRIANGLE, 9, 3.7, 3, "squares in triangle");
  bad += run<4>(CIRCLE, 10, 1.55, 4, "squares in circle");
  bad += run<4>(CIRCLE, 2, 0.6, 5, "squares in circle");
  bad += run<3>(SQUARE, 12, 2.1, 6, "triangles in square");
  bad += run<3>(TRIANGLE, 14, 3.7, 7, "triangles in triangle");
  bad += run<3>(CIRCLE, 13, 1.25, 8, "triangles in circle");
  std::printf(bad ? "%d checks failed\n" : "all checks passed\n", bad);
  return bad ? 1 : 0;
}
