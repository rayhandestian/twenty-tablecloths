// seam.cpp - the endless diagonal seam.
//
//   seam <period p> <band width w> <extra squares q> <seconds> <seed>
//
// Two staircase blocks of straight unit squares lie on either side of a diagonal band. The
// upper block is shifted by (e, e). Everything repeats under the translation (p, -p). The band
// holds w*p cells per period, and we try to cover it with w*p + q squares. The program reports
// the largest shift e for which that works. A positive e with q < p would mean that long
// tables need fewer than one extra square per unit of side.
#include "polish.hpp"
#include <chrono>
static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

struct Shape4 { int base; int m; D nx[4], ny[4], o[4]; D cx, cy; D qx[4], qy[4], lo[4], hi[4]; }; // base < 0: fixed quadrant

struct Seam {
  int p, w, n; D eps = 0;
  std::vector<Shape4> S; // base squares first, then their images, then fixed quadrants
  int baseEdges = 0;
  static constexpr D h = 0.5;
  Seam(int p_, int w_, int q) : p(p_), w(w_), n(w_ * p_ + q) {}
  void build(const D *x) {
    S.clear();
    int reach = p >= 3 ? 1 : 2;
    for (int pass = 0; pass <= 2 * reach; pass++) {
      int sh = pass == 0 ? 0 : (pass % 2 ? (pass + 1) / 2 : -pass / 2);
      for (int i = 0; i < n; i++) {
        Shape4 s; s.base = i; s.m = 4; s.cx = x[3 * i] + sh * p; s.cy = x[3 * i + 1] - sh * p;
        D b; int st; Dirs<4>::split(x[3 * i + 2], b, st); if (std::fabs(b) < 3e-12) b = 0; Dirs<4> t(b);
        for (int k = 0; k < 4; k++) { int d = (st + k) % 4; s.nx[k] = t.x[d]; s.ny[k] = t.y[d]; s.o[k] = s.nx[k] * s.cx + s.ny[k] * s.cy + h; s.qx[k] = s.cx + h * s.nx[k]; s.qy[k] = s.cy + h * s.ny[k]; s.lo[k] = -h; s.hi[k] = h; }
        S.push_back(s);
      }
    }
    // lower block: quadrants x <= i, y <= -i. upper block: x >= i + e, y >= w - 1 - i + e
    for (int i = -w - 4; i <= p + w + 4; i++) {
      Shape4 s; s.base = -1; s.m = 2; s.cx = i; s.cy = -i;
      s.nx[0] = 1; s.ny[0] = 0; s.o[0] = i; s.qx[0] = i; s.qy[0] = -i; s.lo[0] = -1; s.hi[0] = 0;       // side x = i, y from -i-1 to -i
      s.nx[1] = 0; s.ny[1] = 1; s.o[1] = -i; s.qx[1] = i; s.qy[1] = -i; s.lo[1] = 0; s.hi[1] = 1;       // side y = -i, x from i-1 to i (tangent is -x)
      S.push_back(s);
      D X = i + eps, Y = w - 1 - i + eps; s.cx = X; s.cy = Y;
      s.nx[0] = -1; s.ny[0] = 0; s.o[0] = -X; s.qx[0] = X; s.qy[0] = Y; s.lo[0] = -1; s.hi[0] = 0;      // side x = X, tangent (0,-1): y from Y to Y+1
      s.nx[1] = 0; s.ny[1] = -1; s.o[1] = -Y; s.qx[1] = X; s.qy[1] = Y; s.lo[1] = 0; s.hi[1] = 1;       // side y = Y, tangent (1,0): x from X to X+1
      S.push_back(s);
    }
  }
  bool near(const Shape4 &a, const Shape4 &b, D slack) const { // a is a square
    if (b.base >= 0) { D dx = a.cx - b.cx, dy = a.cy - b.cy; D r = 2 * M_SQRT1_2 + slack; return dx * dx + dy * dy < r * r; }
    for (int k = 0; k < 2; k++) if (b.o[k] - b.nx[k] * a.cx - b.ny[k] * a.cy < -(M_SQRT1_2 + slack)) return false;
    return true;
  }
  // uncovered area per period, using a field that only depends on the coordinate across the seam
  D eval(const D *x, D *g) {
    build(x); if (g) std::memset(g, 0, sizeof(D) * 3 * n);
    D E = 0; const D u = M_SQRT1_2;
    std::vector<std::pair<D, D>> iv;
    auto edge = [&](const Shape4 &s, size_t self, int k) {
      D nx = s.nx[k], ny = s.ny[k], tx = -ny, ty = nx, qx = s.qx[k], qy = s.qy[k], lo = s.lo[k], hi = s.hi[k];
      iv.clear();
      for (size_t j = 0; j < S.size(); j++) if (j != self) {
        const Shape4 &t = S[j];
        if (s.base >= 0 ? !near(s, t, 0) : (t.base >= 0 ? !near(t, s, 0) : (t.base < 0 && std::fabs(t.cx - s.cx) + std::fabs(t.cy - s.cy) > 2.5 + w))) continue;
        D a = lo, b = hi; bool ok = true;
        for (int e = 0; e < t.m && ok; e++) {
          D c = t.nx[e] * tx + t.ny[e] * ty, r = t.o[e] - t.nx[e] * qx - t.ny[e] * qy;
          if (std::fabs(c) < 1e-13) { bool same = t.nx[e] * nx + t.ny[e] * ny > 0; if (same ? (r < 0 || (r == 0 && self < j)) : r < 0) ok = false; }
          else if (c > 0) b = std::min(b, r / c); else a = std::max(a, r / c);
          if (a >= b) ok = false;
        }
        if (ok) iv.push_back({a, b});
      }
      std::sort(iv.begin(), iv.end());
      auto emit = [&](D a, D b) {
        D len = b - a, mid = 0.5 * (a + b), v = u * (qx + mid * tx + qy + mid * ty), nu = u * (nx + ny);
        E -= v * nu * len;
        if (g && s.base >= 0) { int i = 3 * s.base; g[i] -= nx * len; g[i + 1] -= ny * len; g[i + 2] += 0.5 * (b * b - a * a); }
      };
      D cur = lo; for (auto &q : iv) { if (q.first > cur) emit(cur, q.first); cur = std::max(cur, q.second); } if (cur < hi) emit(cur, hi);
    };
    for (int i = 0; i < n; i++) for (int k = 0; k < 4; k++) edge(S[i], i, k);
    for (size_t j = 0; j < S.size(); j++) if (S[j].base < 0) { // one period of each staircase
      D along = S[j].nx[0] > 0 ? S[j].cx : S[j].cx - eps; int c = (int)std::lround(along);
      if (c >= 0 && c < p) for (int k = 0; k < 2; k++) edge(S[j], j, k);
    }
    return E;
  }
  D minimize(std::vector<D> &x, int maxit) { // plain L-BFGS
    const int N = 3 * n, H = 7; const D rs = 0.55; std::vector<std::vector<D>> A, B; std::vector<D> rho;
    auto f = [&](const std::vector<D> &z, std::vector<D> &g) { std::vector<D> y = z; for (int i = 0; i < n; i++) y[3 * i + 2] /= rs; g.resize(N); D e = eval(y.data(), g.data()); for (int i = 0; i < n; i++) g[3 * i + 2] /= rs; return e; };
    std::vector<D> z = x, g, zn, gn, d; for (int i = 0; i < n; i++) z[3 * i + 2] *= rs;
    D E = f(z, g), mark = E;
    for (int it = 0; it < maxit && E > 1e-12; it++) {
      d = g; for (auto &v : d) v = -v; std::vector<D> al(A.size());
      for (int q = (int)A.size() - 1; q >= 0; q--) { D a = 0; for (int k = 0; k < N; k++) a += A[q][k] * d[k]; al[q] = a * rho[q]; for (int k = 0; k < N; k++) d[k] -= al[q] * B[q][k]; }
      D gam = 0.35; if (!A.empty()) { D yy = 0; for (D v : B.back()) yy += v * v; gam = 1 / (rho.back() * yy); } for (auto &v : d) v *= gam;
      for (size_t q = 0; q < A.size(); q++) { D b = 0; for (int k = 0; k < N; k++) b += B[q][k] * d[k]; b *= rho[q]; for (int k = 0; k < N; k++) d[k] += A[q][k] * (al[q] - b); }
      D gd = 0, dm = 0, gg = 0;
      for (int k = 0; k < N; k++) { gd += g[k] * d[k]; gg += g[k] * g[k]; dm = std::max(dm, std::fabs(d[k])); }
      if (gg < 1e-24) break;
      if (gd >= 0) { A.clear(); B.clear(); rho.clear(); dm = 0; for (int k = 0; k < N; k++) { d[k] = -0.35 * g[k]; dm = std::max(dm, std::fabs(d[k])); } gd = -0.35 * gg; }
      D t = dm > 0.25 ? 0.25 / dm : 1, En = 0; bool ok = false;
      for (int ls = 0; ls < 22; ls++) { zn = z; for (int k = 0; k < N; k++) zn[k] += t * d[k]; En = f(zn, gn); if (En <= E + 1e-4 * t * gd) { ok = true; break; } t *= 0.4; }
      if (!ok) { if (A.empty()) break; A.clear(); B.clear(); rho.clear(); continue; }
      std::vector<D> s(N), y(N); D sy = 0; for (int k = 0; k < N; k++) { s[k] = zn[k] - z[k]; y[k] = gn[k] - g[k]; sy += s[k] * y[k]; }
      if (sy > 1e-14) { A.push_back(s); B.push_back(y); rho.push_back(1 / sy); if ((int)A.size() > H) { A.erase(A.begin()); B.erase(B.begin()); rho.erase(rho.begin()); } }
      z = zn; g = gn; E = En; if (it % 15 == 14) { if (mark - E < 0.02 * E) break; mark = E; }
    }
    x = z; for (int i = 0; i < n; i++) x[3 * i + 2] /= rs; return E;
  }
  D depthIn(const Shape4 &s, D px, D py) const { D m = 1e9; for (int k = 0; k < s.m; k++) m = std::min(m, s.o[k] - s.nx[k] * px - s.ny[k] * py); return m; }
  // smallest depth over the band, with the critical points that limit it
  D vertices(const D *x, D window, D margin, std::vector<Row> &out) {
    build(x); std::vector<Row> raw; D V = 1e9; const D tol = 1e-10; std::vector<int> nb;
    for (int i = 0; i < n; i++) {
      nb.clear(); for (size_t j = 0; j < S.size(); j++) if ((int)j != i && near(S[i], S[j], 0.12)) nb.push_back((int)j);
      for (size_t a = 0; a < nb.size(); a++) for (size_t b = a + 1; b < nb.size(); b++) {
        const Shape4 *T[3] = {&S[i], &S[nb[a]], &S[nb[b]]};
        if (T[1]->base >= 0 && !near(*T[1], *T[2], 0.12)) continue;
        if (T[1]->base < 0 && T[2]->base >= 0 && !near(*T[2], *T[1], 0.12)) continue;
        for (int u = 0; u < 4; u++) for (int v = 0; v < T[1]->m; v++) for (int w2 = 0; w2 < T[2]->m; w2++) {
          D ax = T[0]->nx[u], ay = T[0]->ny[u], bx = T[1]->nx[v], by = T[1]->ny[v], cx = T[2]->nx[w2], cy = T[2]->ny[w2];
          D ab = ax * by - ay * bx, bc = bx * cy - by * cx, ca = cx * ay - cy * ax, sum = ab + bc + ca; if (std::fabs(sum) < 1e-9) continue;
          D L[3] = {bc / sum, ca / sum, ab / sum}; if (L[0] < -1 || L[1] < -1 || L[2] < -1) continue;
          D oa = T[0]->o[u], ob = T[1]->o[v], oc = T[2]->o[w2], G = L[0] * oa + L[1] * ob + L[2] * oc; if (G > 0.25 || G > V + window) continue;
          D px, py; auto sol = [&](D x1, D y1, D r1, D x2, D y2, D r2, D det) { px = (r1 * y2 - r2 * y1) / det; py = (x1 * r2 - x2 * r1) / det; };
          D A = std::fabs(ab), B = std::fabs(bc), C = std::fabs(ca);
          if (A >= B && A >= C) sol(ax, ay, oa - G, bx, by, ob - G, ab); else if (B >= C) sol(bx, by, ob - G, cx, cy, oc - G, bc); else sol(cx, cy, oc - G, ax, ay, oa - G, ca);
          D low = 1e9; for (auto *t : T) low = std::min(low, depthIn(*t, px, py)); if (low < G - tol - margin) continue;
          D extra = low < G - tol ? 1 : -1e9; bool bad = false;
          for (size_t q = 0; q < S.size() && !bad; q++) if (&S[q] != T[0] && &S[q] != T[1] && &S[q] != T[2]) {
            if (S[q].base >= 0) { D dx = px - S[q].cx, dy = py - S[q].cy; if (dx * dx + dy * dy > 0.66) continue; }
            D e = depthIn(S[q], px, py) - G; if (e > margin) bad = true; extra = std::max(extra, e);
          }
          if (bad) { continue; }
          Row r; r.G = G; r.cnt = 0; r.px = px; r.py = py; int ln[3] = {u, v, w2};
          for (int e = 0; e < 3; e++) if (T[e]->base >= 0) { int c = r.cnt++; r.poly[c] = T[e]->base; r.line[c] = ln[e]; D nx = T[e]->nx[ln[e]], ny = T[e]->ny[ln[e]]; r.gx[c] = L[e] * nx; r.gy[c] = L[e] * ny; r.gt[c] = L[e] * (-ny * (T[e]->cx - px) + nx * (T[e]->cy - py)); }
          for (int c = r.cnt; c < 3; c++) { r.poly[c] = 0; r.line[c] = -1; r.gx[c] = r.gy[c] = r.gt[c] = 0; }
          if (extra <= tol) V = std::min(V, G);
          raw.push_back(r);
        }
      }
    }
    out.clear(); for (auto &r : raw) if (r.G <= V + window) out.push_back(r); return V;
  }
  D polish(std::vector<D> &x, int maxit) {
    SmallLP lp; std::vector<Row> R, R2; std::vector<D> d, y; D rho = 0.03, V = vertices(x.data(), 4 * rho, 2 * rho, R); int slow = 0;
    for (int it = 0; it < maxit && !R.empty(); it++) {
      D tau = lp.solve(R, n, rho, d), pred = tau - V;
      if (tau < -1e8) break;
      if (pred < 1e-12) { rho *= 0.1; if (rho < 1e-10) break; V = vertices(x.data(), 4 * rho + 1e-12, 2 * rho + 1e-12, R); continue; }
      y = x; for (int i = 0; i < 3 * n; i++) y[i] += d[i];
      D V2 = vertices(y.data(), 4 * rho, 2 * rho, R2), ratio = (V2 - V) / pred;
      if (ratio > 0.05) { slow = V2 - V < 1e-11 ? slow + 1 : 0; x = y; V = V2; if (ratio > 0.6) rho = std::min(2 * rho, 0.1); else if (ratio < 0.25) rho *= 0.5; if (slow > 3) break; } else rho *= 0.3;
      if (rho < 1e-11) break;
      V = vertices(x.data(), 4 * rho + 1e-12, 2 * rho + 1e-12, R);
    }
    return V;
  }
  // largest shift for the arrangement near x. Returns -1 when it is hopeless.
  D settle(std::vector<D> &x, D e0) {
    eps = e0;
    D E = minimize(x, 220);
    if (E > 0.02 * n) return -1;
    D e1 = e0, V1 = polish(x, 40); if (V1 < -0.12) return -1;
    D e2 = e1 + 2 * V1; // first guess for the exchange rate
    for (int it = 0; it < 14; it++) {
      eps = e2; D V2 = polish(x, 40);
      if (std::fabs(V2) < 1e-10) { D area = eval(x.data(), nullptr); return area < 1e-7 ? e2 : -1; }
      D slope = std::fabs(e2 - e1) > 1e-14 ? (V2 - V1) / (e2 - e1) : -0.5; if (slope > -0.05 || slope < -3) slope = -0.5;
      e1 = e2; V1 = V2; e2 -= V2 / slope; if (e2 < -0.9 || e2 > 0.9) return -1;
    }
    return std::fabs(V1) < 1e-7 && eval(x.data(), nullptr) < 1e-7 ? e1 : -1;
  }
};

int main(int argc, char **argv) {
  if (argc < 6) { fprintf(stderr, "usage: seam p w q seconds seed\n"); return 1; }
  int p = atoi(argv[1]), w = atoi(argv[2]), q = atoi(argv[3]); double sec = atof(argv[4]), t0 = now(); Rng r(strtoull(argv[5], 0, 10));
  Seam s(p, w, q); int n = s.n; D best = -1; std::vector<D> bx; long tries = 0;
  auto wrap = [&](std::vector<D> &x) { for (int i = 0; i < n; i++) { D t = (x[3 * i] - x[3 * i + 1]) / (2.0 * p), f = std::floor(t); x[3 * i] -= f * p; x[3 * i + 1] += f * p; } };
  auto place = [&](std::vector<D> &x, int i) { D a = r.u(0, p), b = r.u(-0.2, w + 0.2); x[3 * i] = a + b / 2; x[3 * i + 1] = -a + b / 2 ; x[3 * i + 2] = r.u(0, PI / 2); };
  while (now() - t0 < sec) {
    std::vector<D> cur(3 * n), y; D c = -1;
    for (int k = 0; k < 20 && c < -0.9; k++) { for (int i = 0; i < n; i++) place(cur, i); c = s.settle(cur, r.u(-0.1, 0.05)); tries++; }
    int fail = 0; D T = 0.004 * std::exp(r.u(-1, 1));
    while (fail < 40 + 12 * n && now() - t0 < sec) {
      y = cur; D a = r.u();
      if (a < 0.6) { place(y, r.i(n)); if (r.u() < 0.25) place(y, r.i(n)); }
      else if (a < 0.85) { D px = r.u(0, p + 1), py = -px + r.u(0, w); for (int i = 0; i < n; i++) if (std::hypot(y[3 * i] - px, y[3 * i + 1] - py) < 1.1) { y[3 * i] += 0.3 * r.gauss(); y[3 * i + 1] += 0.3 * r.gauss(); y[3 * i + 2] += 0.5 * r.gauss(); } }
      else for (auto &v : y) v += 0.08 * r.gauss();
      wrap(y); D v = s.settle(y, std::max(c, -0.3) + 0.01 * r.u()); tries++;
      if (v > c - T * -std::log(r.u() + 1e-12)) { cur = y; c = v; }
      if (v > best + 1e-7) { best = v; bx = y; fail = 0; } else fail++;
    }
  }
  printf("p=%d w=%d: %d cells, %d squares (%+d): largest shift %.7f  (%ld tries)\n", p, w, w * p, n, q, best, tries);
  printf("X"); for (D v : bx) printf(" %.12g", v); printf("\n");
}
