// cover.hpp - uncovered-area energy for "n unit regular polygons cover a container".
//
// The container K is fixed (square / triangle / circle of a given size). Each of the n
// unit-side regular M-gons has a centre and an angle. The energy is
//     E = area( K minus the union of the polygons ),
// which is zero exactly when K is covered. E and its gradient come from the exposed parts
// of the polygon edges (inside K, not inside another polygon) through Green's theorem:
//     dE/dcentre = - integral of the outward normal over the exposed edge
//     dE/dangle  = + integral of the signed distance from the edge midpoint
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

typedef double D;
static const D PI = 3.14159265358979323846;

struct Rng {
  uint64_t s[2];
  explicit Rng(uint64_t seed = 1) {
    uint64_t z = seed * 0x9E3779B97F4A7C15ULL + 0x1234567ULL;
    for (int i = 0; i < 2; i++) {
      z += 0x9E3779B97F4A7C15ULL;
      uint64_t t = z;
      t = (t ^ (t >> 30)) * 0xBF58476D1CE4E5B9ULL;
      t = (t ^ (t >> 27)) * 0x94D049BB133111EBULL;
      s[i] = t ^ (t >> 31);
    }
  }
  uint64_t next() {
    uint64_t a = s[0], b = s[1], r = a + b;
    b ^= a;
    s[0] = ((a << 24) | (a >> 40)) ^ b ^ (b << 16);
    s[1] = (b << 37) | (b >> 27);
    return r;
  }
  D u() { return (next() >> 11) * (1.0 / 9007199254740992.0); }
  D u(D a, D b) { return a + (b - a) * u(); }
  int i(int n) { return (int)(next() % (uint64_t)n); }
  D gauss() {
    D a = u(), b = u();
    return std::sqrt(-2 * std::log(a + 1e-300)) * std::cos(2 * PI * b);
  }
};

enum Kind { SQUARE = 4, TRIANGLE = 3, CIRCLE = 0, RECT = 2 };
// RECT is a rectangle of rectA*size by rectB*size; set the proportions before use.
inline D rectA = 1, rectB = 1;

// Edge normals are looked up as (base angle, step) with steps of 90 degrees for squares and
// 60 degrees for triangles. Opposite steps are exact negations, so any two parallel edges
// that share a base angle have bitwise equal or opposite normals.
template <int M> struct Dirs {
  static constexpr int Q = M == 4 ? 4 : 6; // directions per full turn
  static D period() { return 2 * PI / Q; }
  D x[Q], y[Q];
  explicit Dirs(D base) {
    D c = std::cos(base), s = std::sin(base);
    if (M == 4) { x[0] = c; y[0] = s; x[1] = -s; y[1] = c; }
    else {
      const D r = 0.86602540378443864676;
      x[0] = c; y[0] = s;
      x[1] = 0.5 * c - r * s; y[1] = r * c + 0.5 * s;
      x[2] = -0.5 * c - r * s; y[2] = r * c - 0.5 * s;
    }
    for (int k = 0; k < Q / 2; k++) { x[k + Q / 2] = -x[k]; y[k + Q / 2] = -y[k]; }
  }
  static void split(D a, D &base, int &step) {
    D P = period(), f = std::floor(a / P);
    base = a - f * P; step = (int)(((long long)f % Q + Q) % Q);
    if (base > P - 3e-12) { base -= P; step = (step + 1) % Q; }
  }
};

// Container centred at the origin. size = side length (square, triangle), radius (circle) or
// scale factor (rectangle).
struct Container {
  Kind kind;
  D size;
  int m = 0;
  D nx[4], ny[4], H[4];   // sides: n.x <= H
  D vx[4], vy[4], len[4]; // vertices, counter-clockwise; side k runs v[k] -> v[k+1]
  Container(Kind k, D s) : kind(k) { set(s); }
  void set(D s) {
    size = s;
    if (kind == CIRCLE) { m = 0; return; }
    m = kind == TRIANGLE ? 3 : 4;
    for (int k = 0; k < m; k++) {
      D a = -PI / 2 + 2 * PI * k / m; // side 0 is the bottom
      nx[k] = std::cos(a); ny[k] = std::sin(a);
      if (kind == RECT) {
        H[k] = (k % 2 ? rectA : rectB) * s / 2; len[k] = (k % 2 ? rectB : rectA) * s;
        vx[k] = (k == 1 || k == 2 ? 0.5 : -0.5) * rectA * s; vy[k] = (k >= 2 ? 0.5 : -0.5) * rectB * s;
      } else {
        H[k] = s / (2 * std::tan(PI / m)); len[k] = s;
        D R = s / (2 * std::sin(PI / m)), b = a - PI / m;
        vx[k] = R * std::cos(b); vy[k] = R * std::sin(b);
      }
    }
  }
  D area() const {
    if (kind == CIRCLE) return PI * size * size;
    D t = 0; for (int k = 0; k < m; k++) t += H[k] * len[k] / 2;
    return t;
  }
  D circumradius() const { return kind == CIRCLE ? size : std::hypot(vx[0], vy[0]); }
  bool inside(D x, D y) const {
    if (kind == CIRCLE) return x * x + y * y <= size * size;
    for (int k = 0; k < m; k++) if (nx[k] * x + ny[k] * y > H[k]) return false;
    return true;
  }
  void sample(Rng &r, D &x, D &y) const {
    D R = circumradius();
    do { x = r.u(-R, R); y = r.u(-R, R); } while (!inside(x, y));
  }
};

static const int MAXN = 130;

template <int M> struct Cover {
  int n;
  Container K;
  D h, R, L;                 // inradius, circumradius, side of the unit polygon
  D ck[M], sk[M];            // rotations by 2 pi k / M
  D wallBase[4];             // base angles of the container sides, for snapping
  int walls = 0;
  Cover(int n_, Container K_) : n(n_), K(K_) {
    L = 1; h = 1 / (2 * std::tan(PI / M)); R = 1 / (2 * std::sin(PI / M));
    for (int k = 0; k < M; k++) { ck[k] = std::cos(2 * PI * k / M); sk[k] = std::sin(2 * PI * k / M); }
    for (int e = 0; e < K.m; e++) {
      D base; int step;
      Dirs<M>::split(-PI / 2 + 2 * PI * e / K.m, base, step);
      for (int w = 0; w < walls; w++) if (std::fabs(wallBase[w] - base) < 1e-9) base = wallBase[w];
      wallBase[walls++] = base;
      Dirs<M> t(base);
      K.nx[e] = t.x[step]; K.ny[e] = t.y[step];
    }
  }

  // An interval of an edge hidden by another polygon, with the lines that bound it.
  // Line codes: j*M+k = edge line k of polygon j, WALL+e = side e of the container,
  // -1 / -2 = the first / second endpoint of the edge itself.
  struct Iv { D a, b; int ia, ib; };
  static const int WALL = 100000;

  struct Lines { D nx[MAXN * M], ny[MAXN * M], qx[MAXN * M], qy[MAXN * M], o[MAXN * M]; };

  // Where lines (n1,q1) and (n2,q2) cross. Always call with the lower code first, so that
  // both edges that meet at a crossing use bit-for-bit the same point. Without this, nearly
  // collinear edges disagree about the crossing and the area can come out falsely small.
  // Not inlined on purpose: inlined copies may be compiled with different fused operations.
  __attribute__((noinline)) static void meet(D n1x, D n1y, D q1x, D q1y, D n2x, D n2y, D q2x, D q2y, D &px, D &py) {
    D det = n1x * n2y - n1y * n2x;
    D t = (n2x * (q2x - q1x) + n2y * (q2y - q1y)) / det; // along the tangent (-n1y, n1x)
    px = q1x - n1y * t; py = q1y + n1x * t;
  }
  inline void crossing(const Lines &W, int c1, int c2, D &px, D &py) const {
    if (c1 > c2) std::swap(c1, c2);
    D ax = W.nx[c1], ay = W.ny[c1], bx, by, rx, ry;
    if (c2 >= WALL) { int e = c2 - WALL; bx = K.nx[e]; by = K.ny[e]; rx = K.H[e] * bx; ry = K.H[e] * by; }
    else { bx = W.nx[c2]; by = W.ny[c2]; rx = W.qx[c2]; ry = W.qy[c2]; }
    meet(ax, ay, W.qx[c1], W.qy[c1], bx, by, rx, ry, px, py);
  }

  // Cut [lo,hi] on line `self` (point q, direction t, normal n, offset o) by the half-plane
  // N.p <= O belonging to line `code`. Returns false if nothing is left.
  inline bool cut(int self, int code, D nx, D ny, D qx, D qy, D o, D tx, D ty,
                  D Nx, D Ny, D Qx, D Qy, D O, D &lo, D &hi, int &il, int &ih) const {
    D b = Nx * tx + Ny * ty;
    if (std::fabs(b) > 1e-3) {
      D t = (Nx * (Qx - qx) + Ny * (Qy - qy)) / b;
      if (b > 0) { if (t < hi) { hi = t; ih = code; } }
      else if (t > lo) { lo = t; il = code; }
      return lo < hi;
    }
    if (std::fabs(b) < 1e-13) {
      // Parallel lines compare one stored offset each, so any number of collinear edges
      // agree on their order. On an exact tie, one of two edges facing the same way stays
      // visible, and two edges back to back hide each other.
      bool same = nx * Nx + ny * Ny > 0;
      if (code >= WALL) return same ? o < O : o >= -O;
      if (self >= WALL) return same ? o <= O : -o <= O;
      return same ? (o < O || (o == O && self > code)) : o + O >= 0;
    }
    D px, py;
    if (self < code) meet(nx, ny, qx, qy, Nx, Ny, Qx, Qy, px, py);
    else meet(Nx, Ny, Qx, Qy, nx, ny, qx, qy, px, py);
    D t = (px - qx) * tx + (py - qy) * ty;
    if (b > 0) { if (t < hi) { hi = t; ih = code; } }
    else if (t > lo) { lo = t; il = code; }
    return lo < hi;
  }

  inline bool clipPoly(const Lines &W, int self, int j, D nx, D ny, D qx, D qy, D o, D tx, D ty,
                       D &lo, D &hi, int &il, int &ih) const {
    for (int k = 0; k < M; k++) {
      int c = j * M + k;
      if (!cut(self, c, nx, ny, qx, qy, o, tx, ty, W.nx[c], W.ny[c], W.qx[c], W.qy[c], W.o[c], lo, hi, il, ih)) return false;
    }
    return true;
  }

  static inline void insertIv(Iv *iv, int &c, Iv v) {
    int p = c++;
    while (p > 0 && iv[p - 1].a > v.a) { iv[p] = iv[p - 1]; p--; }
    iv[p] = v;
  }

  // x = (cx, cy, theta) * n. g may be null. Returns the uncovered area.
  // `residual`, if given, receives the size of the closure defect of the boundary of the
  // uncovered region, which is zero unless rounding made two edges disagree.
  D evalRaw(const D *x, D *g, D *residual) const {
    static thread_local Lines W;
    D base[MAXN];
    for (int i = 0; i < n; i++) {
      int step;
      Dirs<M>::split(x[3 * i + 2], base[i], step);
      bool snapped = false;
      for (int w = 0; w < walls && !snapped; w++) if (std::fabs(base[i] - wallBase[w]) < 3e-12) { base[i] = wallBase[w]; snapped = true; }
      for (int j = 0; j < i && !snapped; j++) if (std::fabs(base[i] - base[j]) < 3e-12) { base[i] = base[j]; snapped = true; }
      Dirs<M> t(base[i]);
      for (int k = 0; k < M; k++) {
        int d = (step + k * (Dirs<M>::Q / M)) % Dirs<M>::Q, a = i * M + k;
        D nx = t.x[d], ny = t.y[d];
        W.nx[a] = nx; W.ny[a] = ny; W.qx[a] = x[3 * i] + h * nx; W.qy[a] = x[3 * i + 1] + h * ny;
        W.o[a] = nx * x[3 * i] + ny * x[3 * i + 1] + h;
      }
    }
    if (g) std::memset(g, 0, sizeof(D) * 3 * n);
    D E = 0, Cx = 0, Cy = 0;
    Iv iv[MAXN];
    const D reach2 = 4 * R * R, halfL = L / 2;
    for (int i = 0; i < n; i++) {
      D cx = x[3 * i], cy = x[3 * i + 1];
      int nb[MAXN], nn = 0;
      for (int j = 0; j < n; j++) if (j != i) {
        D dx = x[3 * j] - cx, dy = x[3 * j + 1] - cy;
        if (dx * dx + dy * dy < reach2) nb[nn++] = j;
      }
      for (int k = 0; k < M; k++) {
        int self = i * M + k;
        D nx = W.nx[self], ny = W.ny[self], tx = -ny, ty = nx, qx = W.qx[self], qy = W.qy[self];
        D lo = -halfL, hi = halfL;
        int il = -1, ih = -2;
        D cxA = 0, cyA = 0, cxB = 0, cyB = 0; // circle crossings
        if (K.kind == CIRCLE) {
          D o = nx * qx + ny * qy, disc = K.size * K.size - o * o;
          if (disc <= 0) continue;
          D r = std::sqrt(disc);
          cxA = nx * o - tx * r; cyA = ny * o - ty * r; cxB = nx * o + tx * r; cyB = ny * o + ty * r;
          D ta = (cxA - qx) * tx + (cyA - qy) * ty, tb = (cxB - qx) * tx + (cyB - qy) * ty;
          if (ta > lo) { lo = ta; il = WALL; }
          if (tb < hi) { hi = tb; ih = WALL; }
          if (lo >= hi) continue;
        } else {
          bool some = true;
          for (int e = 0; e < K.m && some; e++)
            some = cut(self, WALL + e, nx, ny, qx, qy, W.o[self], tx, ty, K.nx[e], K.ny[e], K.H[e] * K.nx[e], K.H[e] * K.ny[e], K.H[e], lo, hi, il, ih);
          if (!some) continue;
        }
        int c = 0;
        bool full = false;
        for (int q = 0; q < nn; q++) {
          Iv v = {lo, hi, -3, -3};
          if (clipPoly(W, self, nb[q], nx, ny, qx, qy, W.o[self], tx, ty, v.a, v.b, v.ia, v.ib)) {
            if (v.ia == -3 && v.ib == -3) { full = true; break; }
            insertIv(iv, c, v);
          }
        }
        if (full) continue;
        auto point = [&](int code, D &px, D &py) {
          if (code == -1) { px = qx - halfL * tx; py = qy - halfL * ty; }
          else if (code == -2) { px = qx + halfL * tx; py = qy + halfL * ty; }
          else if (code == WALL && K.kind == CIRCLE) { px = py = 0; }
          else crossing(W, self, code, px, py);
        };
        auto emit = [&](int ca, int cb) {
          D ax, ay, bx, by;
          point(ca, ax, ay); point(cb, bx, by);
          if (K.kind == CIRCLE) {
            if (ca == WALL) { ax = cxA; ay = cyA; }
            if (cb == WALL) { bx = cxB; by = cyB; }
          }
          E -= 0.5 * (ax * by - ay * bx);
          Cx -= bx - ax; Cy -= by - ay;
          if (g) {
            D ta = (ax - qx) * tx + (ay - qy) * ty, tb = (bx - qx) * tx + (by - qy) * ty, len = tb - ta;
            g[3 * i] -= nx * len;
            g[3 * i + 1] -= ny * len;
            g[3 * i + 2] += 0.5 * (tb * tb - ta * ta);
          }
        };
        D cur = lo; int ic = il;
        for (int q = 0; q < c; q++) {
          if (iv[q].ia != -3 && iv[q].a > cur) emit(ic, iv[q].ia);
          if (iv[q].ib == -3) { cur = hi; ic = -3; break; }
          if (iv[q].b > cur) { cur = iv[q].b; ic = iv[q].ib; }
        }
        if (ic != -3 && cur < hi) emit(ic, ih);
      }
    }
    // uncovered part of the container boundary
    if (K.kind == CIRCLE) {
      D r = K.size;
      struct Arc { D a, b, ax, ay, bx, by; };
      static thread_local std::vector<Arc> arcs;
      arcs.clear();
      for (int i = 0; i < n; i++) {
        struct End { D phi, x, y; } st[M], en[M];
        int c = 0; bool none = false;
        for (int k = 0; k < M; k++) {
          int a = i * M + k;
          D nx = W.nx[a], ny = W.ny[a], o = nx * W.qx[a] + ny * W.qy[a], disc = r * r - o * o;
          if (disc <= 0) { if (o < 0) none = true; continue; }
          D q = std::sqrt(disc), tx = -ny, ty = nx;
          st[c] = {0, nx * o - tx * q, ny * o - ty * q};
          en[c] = {0, nx * o + tx * q, ny * o + ty * q};
          st[c].phi = std::atan2(st[c].y, st[c].x); en[c].phi = std::atan2(en[c].y, en[c].x);
          c++;
        }
        if (none) continue;
        if (c == 0) return 0; // the polygon contains the whole disc
        // hidden arcs of the circle lie between the end of one cut and the start of the next;
        // the first lap only finds how far wrapped cuts reach, the second lap records
        int ord[M];
        for (int k = 0; k < c; k++) {
          int p = k;
          while (p > 0 && st[ord[p - 1]].phi > st[k].phi) { ord[p] = ord[p - 1]; p--; }
          ord[p] = k;
        }
        D reach = -1e9; int last = -1;
        for (int lap = 0; lap < 2; lap++) for (int z = 0; z < c; z++) {
          int k = ord[z];
          D a = st[k].phi + 2 * PI * lap, w = en[k].phi - st[k].phi; if (w < 0) w += 2 * PI;
          if (lap == 1 && a > reach) arcs.push_back({reach, a, en[last].x, en[last].y, st[k].x, st[k].y});
          if (a + w > reach) { reach = a + w; last = k; }
        }
      }
      // normalise the arcs to start in [-pi, pi)
      for (auto &v : arcs) while (v.a >= PI) { v.a -= 2 * PI; v.b -= 2 * PI; }
      if (arcs.empty()) E += PI * r * r;
      else {
        std::sort(arcs.begin(), arcs.end(), [](const Arc &p, const Arc &q) { return p.a < q.a; });
        D reach = -1e9; const Arc *last = nullptr;
        for (int lap = 0; lap < 2; lap++) for (const Arc &v : arcs) {
          D a = v.a + 2 * PI * lap, b = v.b + 2 * PI * lap;
          if (lap == 1 && a > reach) {
            E += 0.5 * r * r * (a - reach);
            Cx += v.ax - last->bx; Cy += v.ay - last->by;
          }
          if (b > reach) { reach = b; last = &v; }
        }
      }
    } else {
      for (int e = 0; e < K.m; e++) {
        int self = WALL + e;
        D nx = K.nx[e], ny = K.ny[e], tx = -ny, ty = nx, qx = K.H[e] * nx, qy = K.H[e] * ny;
        D lo = -K.len[e] / 2, hi = K.len[e] / 2;
        int c = 0; bool full = false;
        for (int j = 0; j < n && !full; j++) {
          if (std::fabs(nx * x[3 * j] + ny * x[3 * j + 1] - K.H[e]) >= R) continue;
          Iv v = {lo, hi, -3, -3};
          if (clipPoly(W, self, j, nx, ny, qx, qy, K.H[e], tx, ty, v.a, v.b, v.ia, v.ib)) {
            if (v.ia == -3 && v.ib == -3) full = true; else insertIv(iv, c, v);
          }
        }
        if (full) continue;
        int e2 = (e + 1) % K.m;
        auto emit = [&](int ca, int cb) {
          D ax, ay, bx, by;
          if (ca == -1) { ax = K.vx[e]; ay = K.vy[e]; } else crossing(W, self, ca, ax, ay);
          if (cb == -2) { bx = K.vx[e2]; by = K.vy[e2]; } else crossing(W, self, cb, bx, by);
          E += 0.5 * (ax * by - ay * bx);
          Cx += bx - ax; Cy += by - ay;
        };
        D cur = lo; int ic = -1;
        for (int q = 0; q < c; q++) {
          if (iv[q].ia != -3 && iv[q].a > cur) emit(ic, iv[q].ia);
          if (iv[q].ib == -3) { ic = -3; break; }
          if (iv[q].b > cur) { cur = iv[q].b; ic = iv[q].ib; }
        }
        if (ic != -3 && cur < hi) emit(ic, -2);
      }
    }
    if (residual) *residual = std::fabs(Cx) + std::fabs(Cy);
    return E;
  }

  // Energy with a guard: if rounding left the boundary open, nudge the input and retry.
  D eval(const D *x, D *g) const {
    D res = 0, E = evalRaw(x, g, &res);
    if (res < 1e-8 && E > -1e-12) return E;
    static thread_local Rng jig(12345);
    std::vector<D> y(x, x + 3 * n);
    for (int k = 0; k < 6; k++) {
      D mag = 1e-12 * std::pow(10.0, k);
      for (int i = 0; i < 3 * n; i++) y[i] = x[i] + mag * (2 * jig.u() - 1);
      E = evalRaw(y.data(), g, &res);
      if (res < 1e-8 && E > -1e-12) return std::max(E, 0.0);
    }
    return std::fabs(E) + res;
  }

  bool covered(const D *x, D px, D py) const {
    for (int i = 0; i < n; i++) {
      D dx = px - x[3 * i], dy = py - x[3 * i + 1];
      D c = std::cos(x[3 * i + 2]), s = std::sin(x[3 * i + 2]);
      bool in = true;
      for (int k = 0; k < M && in; k++) {
        D nx = c * ck[k] - s * sk[k], ny = s * ck[k] + c * sk[k];
        if (nx * dx + ny * dy > h) in = false;
      }
      if (in) return true;
    }
    return false;
  }

  // Limited-memory BFGS. Returns the final energy; x is updated in place.
  // Stops early when E < tolE, or when progress stalls above `giveUp`.
  D minimize(D *x, int maxit, D tolE, D giveUp = 0, int *evals = nullptr) const {
    const int N = 3 * n, H = 8;
    const D rs = 0.55; // angle scale: internal variable is rs*theta
    static thread_local std::vector<D> buf;
    buf.assign((size_t)N * (2 * H + 6), 0.0);
    D *S = &buf[0], *Y = &buf[N * H], *z = &buf[2 * N * H], *g = z + N, *zn = g + N, *gn = zn + N, *d = gn + N, *xt = d + N;
    D rho[H], al[H];
    auto f = [&](const D *zz, D *gg) {
      for (int i = 0; i < n; i++) { xt[3 * i] = zz[3 * i]; xt[3 * i + 1] = zz[3 * i + 1]; xt[3 * i + 2] = zz[3 * i + 2] / rs; }
      D e = eval(xt, gg);
      for (int i = 0; i < n; i++) gg[3 * i + 2] /= rs;
      if (evals) ++*evals;
      return e;
    };
    for (int i = 0; i < n; i++) { z[3 * i] = x[3 * i]; z[3 * i + 1] = x[3 * i + 1]; z[3 * i + 2] = x[3 * i + 2] * rs; }
    D E = f(z, g);
    int cnt = 0, head = 0, stall = 0;
    D Emark = E;
    for (int it = 0; it < maxit && E > tolE; it++) {
      for (int k = 0; k < N; k++) d[k] = -g[k];
      for (int q = 0; q < cnt; q++) {
        int j = (head - 1 - q + 2 * H) % H;
        D a = 0; for (int k = 0; k < N; k++) a += S[j * N + k] * d[k];
        al[j] = a * rho[j];
        for (int k = 0; k < N; k++) d[k] -= al[j] * Y[j * N + k];
      }
      D gam = 0.35;
      if (cnt) {
        int j = (head - 1 + H) % H;
        D yy = 0; for (int k = 0; k < N; k++) yy += Y[j * N + k] * Y[j * N + k];
        gam = 1 / (rho[j] * yy);
      }
      for (int k = 0; k < N; k++) d[k] *= gam;
      for (int q = cnt - 1; q >= 0; q--) {
        int j = (head - 1 - q + 2 * H) % H;
        D b = 0; for (int k = 0; k < N; k++) b += Y[j * N + k] * d[k];
        b *= rho[j];
        for (int k = 0; k < N; k++) d[k] += S[j * N + k] * (al[j] - b);
      }
      D gd = 0, gg = 0, dm = 0;
      for (int k = 0; k < N; k++) { gd += g[k] * d[k]; gg += g[k] * g[k]; dm = std::max(dm, std::fabs(d[k])); }
      if (gg < 1e-24) break;
      if (gd >= 0) { for (int k = 0; k < N; k++) d[k] = -0.35 * g[k]; gd = -0.35 * gg; cnt = 0; dm = 0; for (int k = 0; k < N; k++) dm = std::max(dm, std::fabs(d[k])); }
      D t = dm > 0.25 ? 0.25 / dm : 1.0;
      D En = 0; bool ok = false;
      for (int ls = 0; ls < 25; ls++) {
        for (int k = 0; k < N; k++) zn[k] = z[k] + t * d[k];
        En = f(zn, gn);
        if (En <= E + 1e-4 * t * gd) { ok = true; break; }
        D t2 = -gd * t * t / (2 * (En - E - gd * t));
        t = (t2 > 0.1 * t && t2 < 0.6 * t) ? t2 : 0.4 * t;
      }
      if (!ok) { if (cnt == 0) break; cnt = 0; continue; }
      D sy = 0, yy = 0;
      for (int k = 0; k < N; k++) {
        D s = zn[k] - z[k], y = gn[k] - g[k];
        S[head * N + k] = s; Y[head * N + k] = y; sy += s * y; yy += y * y;
      }
      if (sy > 1e-12 * yy && sy > 0) { rho[head] = 1 / sy; head = (head + 1) % H; cnt = std::min(cnt + 1, H); }
      std::memcpy(z, zn, sizeof(D) * N); std::memcpy(g, gn, sizeof(D) * N);
      E = En;
      if ((it + 1) % 15 == 0) {
        D drop = Emark - E;
        if (E > giveUp && drop < 0.02 * (E - giveUp)) break;
        if (drop < 1e-5 * E) { if (++stall >= 2) break; } else stall = 0;
        Emark = E;
      }
    }
    for (int i = 0; i < n; i++) { x[3 * i] = z[3 * i]; x[3 * i + 1] = z[3 * i + 1]; x[3 * i + 2] = z[3 * i + 2] / rs; }
    return E;
  }

  // Uncovered area that would appear if polygon i were removed.
  void uniqueArea(const D *x, D E, std::vector<D> &out) const {
    out.assign(n, 0);
    std::vector<D> y(3 * n);
    Cover<M> sub(n - 1, K);
    for (int i = 0; i < n; i++) {
      int p = 0;
      for (int j = 0; j < n; j++) if (j != i) { for (int c = 0; c < 3; c++) y[3 * p + c] = x[3 * j + c]; p++; }
      out[i] = sub.eval(y.data(), nullptr) - E;
    }
  }
};
