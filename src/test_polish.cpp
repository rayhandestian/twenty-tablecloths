// The polish step must reach known optimal sizes from crude starts and never exceed them.
#include "polish.hpp"
#include <chrono>
int main() {
  struct Case { int M; Kind k; int n; D known; const char *name; } cs[] = {
    {4, SQUARE, 3, 1.2720196495, "3 squares cover a square (Dudeney)"},
    {4, SQUARE, 7, 2.2071067812, "7 squares cover a square (Green)"},
    {4, SQUARE, 8, 2.4142135624, "8 squares cover a square (Green)"},
    {3, TRIANGLE, 3, 1.5, "3 triangles cover a triangle"},
    {3, TRIANGLE, 6, 7.0 / 3, "6 triangles cover a triangle"},
    {3, CIRCLE, 6, 0.8660254038, "6 triangles cover a circle"},
    {4, CIRCLE, 4, 1.0, "4 squares cover a circle (Green)"},
    {4, CIRCLE, 3, 0.794, "3 squares cover a circle (Green, 3 digits)"},
  };
  int bad = 0;
  for (auto &q : cs) {
    Rng r(3); D best = 0, worstCheck = 0; double tp = 0; int np = 0;
    auto go = [&](auto tag) {
      constexpr int M = decltype(tag)::value;
      for (int rep = 0; rep < 1500; rep++) {
        D s = q.known * r.u(1.0, 1.02);
        Cover<M> c(q.n, Container(q.k, s));
        std::vector<D> x(3 * q.n);
        for (int i = 0; i < q.n; i++) { c.K.sample(r, x[3 * i], x[3 * i + 1]); x[3 * i + 2] = r.u(0, 6); }
        D E = c.minimize(x.data(), 250, 1e-14);
        if (E > 0.02 * c.K.area()) continue;
        auto t0 = std::chrono::steady_clock::now();
        Polisher<M> p(c);
        D V = p.run(x), size = p.sizeOf(V);
        tp += std::chrono::duration<D>(std::chrono::steady_clock::now() - t0).count(); np++;
        if (size > best) {
          best = size;
          std::vector<D> y = x; D f = size / s;
          for (int i = 0; i < q.n; i++) { y[3 * i] *= f; y[3 * i + 1] *= f; }
          Cover<M> c2(q.n, Container(q.k, size * (1 - 1e-9)));
          worstCheck = c2.eval(y.data(), nullptr);
        }
      }
    };
    if (q.M == 4) go(std::integral_constant<int, 4>()); else go(std::integral_constant<int, 3>());
    bool ok = best > q.known - 1e-6 && best < q.known + (q.known == 0.794 ? 1e-3 : 1e-6) && worstCheck < 1e-12;
    printf("%-45s best %.9f known %.9f  leftover area %.1e  %.2f ms per polish  %s\n", q.name, best, q.known, worstCheck, 1e3 * tp / std::max(np, 1), ok ? "ok" : "FAIL");
    bad += !ok;
  }
  return bad;
}
