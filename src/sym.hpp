// sym.hpp - symmetric configurations.
//
// A configuration is described by representatives. Each polygon of the full covering is an
// image of one representative under a rotation or a mirror, so the energy, its gradient and
// the polishing step only ever change the representatives.
#pragma once
#include "polish.hpp"

struct Sym {
  struct Image { int rep; D a, b, c, d, sg, off; }; // centre = [a b; c d](x,y), angle = sg*angle + off
  std::vector<Image> im;
  std::vector<char> type;      // 0 free (x, y, angle), 1 at the centre (angle), 2 on a mirror (position)
  std::vector<D> ux, uy, fix;  // type 2: mirror direction and the fixed angle
  int reps() const { return (int)type.size(); }
  int n() const { return (int)im.size(); }

  static Sym plain(int n) {
    Sym s;
    for (int i = 0; i < n; i++) { s.type.push_back(0); s.im.push_back({i, 1, 0, 0, 1, 1, 0}); }
    s.ux.assign(n, 0); s.uy.assign(n, 0); s.fix.assign(n, 0);
    return s;
  }
  // rotations by 2 pi / k: `fr` free orbits of size k, plus an optional centred polygon
  static Sym cyclic(int k, int fr, bool centre) {
    Sym s;
    for (int r = 0; r < fr; r++) {
      s.type.push_back(0);
      for (int j = 0; j < k; j++) {
        D t = 2 * PI * j / k, c = std::cos(t), q = std::sin(t);
        s.im.push_back({r, c, -q, q, c, 1, t});
      }
    }
    if (centre) { s.type.push_back(1); s.im.push_back({fr, 1, 0, 0, 1, 1, 0}); }
    s.ux.assign(s.reps(), 0); s.uy.assign(s.reps(), 0); s.fix.assign(s.reps(), 0);
    return s;
  }
  // mirror in the line through the origin at angle al: `pairs` mirrored pairs and `on`
  // polygons on the mirror, each symmetric about it in one of two ways
  static Sym mirror(D al, int pairs, int on, int M, Rng &r) {
    Sym s;
    D c2 = std::cos(2 * al), s2 = std::sin(2 * al);
    for (int p = 0; p < pairs; p++) {
      s.type.push_back(0); s.ux.push_back(0); s.uy.push_back(0); s.fix.push_back(0);
      s.im.push_back({p, 1, 0, 0, 1, 1, 0});
      s.im.push_back({p, c2, s2, s2, -c2, -1, 2 * al});
    }
    for (int p = 0; p < on; p++) {
      s.type.push_back(2); s.ux.push_back(std::cos(al)); s.uy.push_back(std::sin(al));
      s.fix.push_back(al + (r.u() < 0.5 ? 0 : PI / M));
      s.im.push_back({pairs + p, 1, 0, 0, 1, 1, 0});
    }
    return s;
  }
  // a rotation group combined with mirrors is reached through its subgroups above

  void expand(const D *z, D *x) const {
    for (int i = 0; i < n(); i++) {
      const Image &g = im[i]; int r = g.rep;
      D px = z[3 * r], py = z[3 * r + 1], th = z[3 * r + 2];
      if (type[r] == 1) { px = py = 0; }
      else if (type[r] == 2) { py = px * uy[r]; px = px * ux[r]; th = fix[r]; }
      x[3 * i] = g.a * px + g.b * py; x[3 * i + 1] = g.c * px + g.d * py; x[3 * i + 2] = g.sg * th + g.off;
    }
  }
  // gradient of one polygon -> gradient of its representative
  void pull(int i, D gx, D gy, D gt, D &hx, D &hy, D &ht) const {
    const Image &g = im[i]; int r = g.rep;
    D ax = g.a * gx + g.c * gy, ay = g.b * gx + g.d * gy, at = g.sg * gt;
    if (type[r] == 0) { hx = ax; hy = ay; ht = at; }
    else if (type[r] == 1) { hx = hy = 0; ht = at; }
    else { hx = ax * ux[r] + ay * uy[r]; hy = ht = 0; }
  }
};

// L-BFGS on the representatives
template <int M> D minimizeSym(const Cover<M> &c, const Sym &S, std::vector<D> &x, int maxit, D tolE) {
  const int R = S.reps(), N = 3 * R, H = 8, n = c.n;
  const D rs = 0.55;
  static thread_local std::vector<D> buf, fx, fg;
  buf.assign((size_t)N * (2 * H + 6), 0.0); fx.resize(3 * n); fg.resize(3 * n);
  D *Sv = &buf[0], *Y = &buf[N * H], *z = &buf[2 * N * H], *g = z + N, *zn = g + N, *gn = zn + N, *d = gn + N, *xt = d + N;
  D rho[H], al[H];
  D mult = (D)n / R; // orbits move together, so the reduced gradient is larger by this factor
  auto f = [&](const D *zz, D *gg) {
    for (int r = 0; r < R; r++) { xt[3 * r] = zz[3 * r]; xt[3 * r + 1] = zz[3 * r + 1]; xt[3 * r + 2] = zz[3 * r + 2] / rs; }
    S.expand(xt, fx.data());
    D e = c.eval(fx.data(), fg.data());
    std::memset(gg, 0, sizeof(D) * N);
    for (int i = 0; i < n; i++) {
      D a, b, t; S.pull(i, fg[3 * i], fg[3 * i + 1], fg[3 * i + 2], a, b, t);
      int r = S.im[i].rep; gg[3 * r] += a; gg[3 * r + 1] += b; gg[3 * r + 2] += t / rs;
    }
    return e;
  };
  for (int r = 0; r < R; r++) { z[3 * r] = x[3 * r]; z[3 * r + 1] = x[3 * r + 1]; z[3 * r + 2] = x[3 * r + 2] * rs; }
  D E = f(z, g);
  int cnt = 0, head = 0, stall = 0;
  D Emark = E;
  for (int it = 0; it < maxit && E > tolE; it++) {
    for (int k = 0; k < N; k++) d[k] = -g[k];
    for (int q = 0; q < cnt; q++) {
      int j = (head - 1 - q + 2 * H) % H;
      D a = 0; for (int k = 0; k < N; k++) a += Sv[j * N + k] * d[k];
      al[j] = a * rho[j];
      for (int k = 0; k < N; k++) d[k] -= al[j] * Y[j * N + k];
    }
    D gam = 0.35 / mult;
    if (cnt) { int j = (head - 1 + H) % H; D yy = 0; for (int k = 0; k < N; k++) yy += Y[j * N + k] * Y[j * N + k]; gam = 1 / (rho[j] * yy); }
    for (int k = 0; k < N; k++) d[k] *= gam;
    for (int q = cnt - 1; q >= 0; q--) {
      int j = (head - 1 - q + 2 * H) % H;
      D b = 0; for (int k = 0; k < N; k++) b += Y[j * N + k] * d[k];
      b *= rho[j];
      for (int k = 0; k < N; k++) d[k] += Sv[j * N + k] * (al[j] - b);
    }
    D gd = 0, gg = 0, dm = 0;
    for (int k = 0; k < N; k++) { gd += g[k] * d[k]; gg += g[k] * g[k]; dm = std::max(dm, std::fabs(d[k])); }
    if (gg < 1e-24) break;
    if (gd >= 0) { cnt = 0; dm = 0; for (int k = 0; k < N; k++) { d[k] = -0.35 / mult * g[k]; dm = std::max(dm, std::fabs(d[k])); } gd = -0.35 / mult * gg; }
    D t = dm > 0.25 ? 0.25 / dm : 1.0, En = 0; bool ok = false;
    for (int ls = 0; ls < 25; ls++) {
      for (int k = 0; k < N; k++) zn[k] = z[k] + t * d[k];
      En = f(zn, gn);
      if (En <= E + 1e-4 * t * gd) { ok = true; break; }
      D t2 = -gd * t * t / (2 * (En - E - gd * t));
      t = (t2 > 0.1 * t && t2 < 0.6 * t) ? t2 : 0.4 * t;
    }
    if (!ok) { if (cnt == 0) break; cnt = 0; continue; }
    D sy = 0, yy = 0;
    for (int k = 0; k < N; k++) { D s = zn[k] - z[k], y = gn[k] - g[k]; Sv[head * N + k] = s; Y[head * N + k] = y; sy += s * y; yy += y * y; }
    if (sy > 1e-12 * yy && sy > 0) { rho[head] = 1 / sy; head = (head + 1) % H; cnt = std::min(cnt + 1, H); }
    std::memcpy(z, zn, sizeof(D) * N); std::memcpy(g, gn, sizeof(D) * N);
    E = En;
    if ((it + 1) % 15 == 0) {
      D drop = Emark - E;
      if (drop < 0.02 * E) break;
      if (drop < 1e-5 * E) { if (++stall >= 2) break; } else stall = 0;
      Emark = E;
    }
  }
  for (int r = 0; r < R; r++) { x[3 * r] = z[3 * r]; x[3 * r + 1] = z[3 * r + 1]; x[3 * r + 2] = z[3 * r + 2] / rs; }
  return E;
}

// Max-min polish on the representatives (see polish.hpp)
template <int M> D polishSym(Polisher<M> &P, const Sym &S, std::vector<D> &z, int maxit, D rho0, D quitBelow, int escapes = 0) {
  const int R = S.reps(), n = P.n;
  static thread_local std::vector<Row> rows, red, r2;
  std::vector<D> x(3 * n), y, d, xx(3 * n);
  auto reduce = [&](std::vector<Row> &in) {
    red.clear();
    for (auto &q : in) {
      // one row per orbit is enough: keep those whose first polygon is a stored representative
      Row w = q;
      for (int e = 0; e < q.cnt; e++) {
        S.pull(q.poly[e], q.gx[e], q.gy[e], q.gt[e], w.gx[e], w.gy[e], w.gt[e]);
        w.poly[e] = S.im[q.poly[e]].rep;
      }
      bool dup = false;
      for (auto &v : red) {
        if (std::fabs(v.G - w.G) > 1e-13 || v.cnt != w.cnt) continue;
        D diff = 0;
        // compare as sums over representatives
        for (int e = 0; e < w.cnt && diff < 1e-11; e++) {
          D a = 0, b = 0, t = 0;
          for (int f = 0; f < w.cnt; f++) {
            if (w.poly[f] == w.poly[e]) { a += w.gx[f]; b += w.gy[f]; t += w.gt[f]; }
            if (v.poly[f] == w.poly[e]) { a -= v.gx[f]; b -= v.gy[f]; t -= v.gt[f]; }
          }
          diff += std::fabs(a) + std::fabs(b) + std::fabs(t);
        }
        if (diff < 1e-11) { dup = true; break; }
      }
      if (!dup) red.push_back(w);
    }
  };
  auto climb = [&](std::vector<D> &z, D rho0, D quitBelow) {
  D rho = rho0;
  S.expand(z.data(), x.data());
  D V = P.vertices(x.data(), 4 * rho, 2 * rho, rows);
  int slow = 0;
  for (int it = 0; it < maxit; it++) {
    if (rows.empty()) break;
    reduce(rows);
    D tau = P.lp.solve(red, R, rho, d);
    if (tau < -1e8) break;
    D pred = tau - V;
    if (quitBelow > 0 && it >= 6 && P.sizeOf(V + 6 * std::max(pred, 0.0) + 1e-4) < quitBelow) break;
    if (pred < 1e-13) { rho *= 0.1; if (rho < 1e-11) break; V = P.vertices(x.data(), 4 * rho + 1e-12, 2 * rho + 1e-12, rows); continue; }
    y = z; for (int i = 0; i < 3 * R; i++) y[i] += d[i];
    S.expand(y.data(), xx.data());
    D V2 = P.vertices(xx.data(), 4 * rho, 2 * rho, r2);
    D ratio = (V2 - V) / pred;
    if (ratio > 0.05) {
      slow = V2 - V < 1e-12 ? slow + 1 : 0;
      z = y; x = xx; V = V2;
      if (ratio > 0.6) rho = std::min(rho * 2, 0.1); else if (ratio < 0.25) rho *= 0.5;
      if (slow > 4) break;
    } else rho *= 0.3;
    if (rho < 1e-12) break;
    V = P.vertices(x.data(), 4 * rho + 1e-12, 2 * rho + 1e-12, rows);
  }
  return V;
  };
  D best = climb(z, rho0, quitBelow);
  static thread_local Rng coin(2027);
  for (int t = 0; t < escapes; t++) { // see Polisher::relaxTies
    static const D step[5] = {3e-3, 3e-4, 1e-3, 1e-2, 1e-4};
    D rho = step[t % 5];
    S.expand(z.data(), x.data());
    P.vertices(x.data(), 4 * rho, 2 * rho, rows);
    Polisher<M>::relaxTies(rows, coin, t < 5 ? 0.0 : 0.5);
    if (rows.empty()) continue;
    reduce(rows);
    if (P.lp.solve(red, R, rho, d) < -1e8) continue;
    std::vector<D> w = z; for (int i = 0; i < 3 * R; i++) w[i] += d[i];
    D V2 = climb(w, rho, 0);
    if (V2 > best + 1e-10 && V2 < 1e8) { z = w; best = V2; t = -1; }
  }
  return best;
}
