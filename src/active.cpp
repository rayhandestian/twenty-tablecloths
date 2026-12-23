// active.cpp - list the critical points of the best covering of each line on stdin.
// Input lines as in run files. Output: "S shape container n size x..." then one "R" line per critical
// point: number of edges, then polygon.edge for each, the wall (side, corner or -1) and the point.
#include "polish.hpp"
#include <iostream>
#include <sstream>
#include <string>
template <int M> void go(Kind k, int n, D s, std::vector<D> x) {
  Cover<M> c(n, Container(k, s)); Polisher<M> p(c); std::vector<Row> R;
  D V = p.run(x, 200, 1e-3); D f = p.sizeOf(V) / s; s *= f; for (int i = 0; i < n; i++) { x[3 * i] *= f; x[3 * i + 1] *= f; }
  Cover<M> c2(n, Container(k, s)); Polisher<M> q(c2); V = q.vertices(x.data(), 2e-9, 2e-9, R);
  printf("S %d %d %d %.17g", M, (int)k, n, s); for (D v : x) printf(" %.17g", v); printf("\n");
  for (auto &r : R) {
    int wall = -1;
    if (r.cnt < 3 && k != CIRCLE) { // which side(s) does the point lie on
      for (int e = 0; e < c2.K.m; e++) if (std::fabs(c2.K.nx[e] * r.px + c2.K.ny[e] * r.py - c2.K.H[e]) < 1e-7) wall = wall < 0 ? e : 100 + 10 * wall + e;
    }
    printf("R %d", r.cnt); for (int e = 0; e < r.cnt; e++) printf(" %d.%d", r.poly[e], r.line[e] % M); printf(" %d %.17g %.17g %.3g", wall, r.px, r.py, r.G); for (int e = 0; e < r.cnt; e++) printf(" %.17g %.17g %.17g", r.gx[e], r.gy[e], r.gt[e]); printf("\n");
  }
}
int main() {
  std::string l;
  while (std::getline(std::cin, l)) { std::istringstream is(l); int M, k, n; D s; if (!(is >> M >> k >> n >> s)) continue; std::vector<D> x(3 * n); for (auto &v : x) is >> v; if (M == 4) go<4>((Kind)k, n, s, x); else go<3>((Kind)k, n, s, x); }
}
