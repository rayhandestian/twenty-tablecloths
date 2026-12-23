// polish.hpp - push an almost-covering to the nearest local optimum.
//
// For a point p let depth(p) = max over polygons i of min over edges a of (o_ia - n_ia . p):
// how far p is inside the polygon that covers it best. The container is covered when
//     V = min over p in K of depth(p)  >= 0,
// and a configuration with value V at container size s covers size s*h/(h - V) after
// rescaling (h = inradius of the unit polygon). depth is piecewise linear, so V is attained
// at a vertex: three edges from three polygons, two edges on the container boundary, or one
// edge at a container corner. Each step linearises all nearly critical vertices and solves
//     maximise tau  subject to  G_m + grad G_m . d >= tau,  |d| <= trust radius
// with a small interior-point method.
#pragma once
#include "cover.hpp"

struct Row { // one linearised vertex
  D G;
  int cnt;          // number of edges involved
  int poly[3];
  D gx[3], gy[3], gt[3];
  D px, py;
  int line[3];
  D cov;            // how much deeper some other polygon covers this point (negative: it does not)
};

// minimise -tau subject to tau - grad.d <= G, |d| <= rho (angles: |d| <= rho/0.7)
struct SmallLP {
  int N;
  std::vector<D> H, rhs, dz, z, w, y, dw, dy, bl, bu, yl, yu, dyl, dyu, tmp;
  bool chol(std::vector<D> &A, int n) {
    for (int j = 0; j < n; j++) {
      D *Aj = &A[j * n];
      D d = Aj[j];
      for (int k = 0; k < j; k++) d -= Aj[k] * Aj[k];
      if (!(d > 0)) return false;
      d = std::sqrt(d); Aj[j] = d; D inv = 1 / d;
      for (int i = j + 1; i < n; i++) {
        D *Ai = &A[i * n]; D s = Ai[j];
        for (int k = 0; k < j; k++) s -= Ai[k] * Aj[k];
        Ai[j] = s * inv;
      }
    }
    return true;
  }
  void solveChol(const std::vector<D> &A, int n, std::vector<D> &b) {
    for (int i = 0; i < n; i++) { D s = b[i]; for (int k = 0; k < i; k++) s -= A[i * n + k] * b[k]; b[i] = s / A[i * n + i]; }
    for (int i = n - 1; i >= 0; i--) { D s = b[i]; for (int k = i + 1; k < n; k++) s -= A[k * n + i] * b[k]; b[i] = s / A[i * n + i]; }
  }
  // returns tau; step in d (length 3n)
  D solve(const std::vector<Row> &R, int n, D rho, std::vector<D> &d) {
    N = 3 * n + 1;
    int m = (int)R.size();
    std::vector<D> cap(3 * n);
    for (int i = 0; i < 3 * n; i++) cap[i] = i % 3 == 2 ? rho / 0.7 : rho;
    D Gmin = 1e9; for (auto &r : R) Gmin = std::min(Gmin, r.G);
    D scale = rho;
    z.assign(N, 0); z[N - 1] = Gmin - scale;
    w.resize(m); y.resize(m); dw.resize(m); dy.resize(m);
    auto Az = [&](const Row &r, const std::vector<D> &v) {
      D a = v[N - 1];
      for (int c = 0; c < r.cnt; c++) { int i = 3 * r.poly[c]; a -= r.gx[c] * v[i] + r.gy[c] * v[i + 1] + r.gt[c] * v[i + 2]; }
      return a;
    };
    int nb = 3 * n;
    yl.assign(nb, 0); yu.assign(nb, 0); dyl.assign(nb, 0); dyu.assign(nb, 0);
    D mu = scale / m;
    for (int k = 0; k < m; k++) { w[k] = R[k].G - z[N - 1]; y[k] = mu / w[k]; }
    for (int i = 0; i < nb; i++) yl[i] = yu[i] = mu / cap[i];
    std::vector<D> sl(m, 0), sbl(nb, 0), sbu(nb, 0), rd(N);
    int tot = m + 2 * nb;
    for (int it = 0; it < 60; it++) {
      // dual residual: c + A'y + yu - yl
      std::fill(rd.begin(), rd.end(), 0.0); rd[N - 1] = -1;
      D gap = 0;
      for (int k = 0; k < m; k++) {
        const Row &r = R[k]; rd[N - 1] += y[k]; gap += y[k] * w[k];
        for (int c = 0; c < r.cnt; c++) { int i = 3 * r.poly[c]; rd[i] -= y[k] * r.gx[c]; rd[i + 1] -= y[k] * r.gy[c]; rd[i + 2] -= y[k] * r.gt[c]; }
      }
      D rn = 0;
      for (int i = 0; i < nb; i++) { rd[i] += yu[i] - yl[i]; gap += yu[i] * (cap[i] - z[i]) + yl[i] * (cap[i] + z[i]); }
      for (int i = 0; i < N; i++) rn = std::max(rn, std::fabs(rd[i]));
      mu = gap / tot;
      if (gap < 1e-9 * scale && rn < 1e-9) break;
      H.assign((size_t)N * N, 0);
      for (int k = 0; k < m; k++) {
        const Row &r = R[k]; D q = y[k] / w[k];
        int id[10]; D v[10]; int c = 0;
        for (int e = 0; e < r.cnt; e++) { int i = 3 * r.poly[e]; id[c] = i; v[c++] = -r.gx[e]; id[c] = i + 1; v[c++] = -r.gy[e]; id[c] = i + 2; v[c++] = -r.gt[e]; }
        id[c] = N - 1; v[c++] = 1;
        for (int a = 0; a < c; a++) for (int b = 0; b < c; b++) if (id[a] >= id[b]) H[id[a] * N + id[b]] += q * v[a] * v[b];
      }
      for (int i = 0; i < nb; i++) H[i * N + i] += yu[i] / (cap[i] - z[i]) + yl[i] / (cap[i] + z[i]);
      H[N * N - 1] += 1e-14;
      if (!chol(H, N)) break;
      auto direction = [&](D sig, bool corr) {
        rhs.assign(N, 0);
        for (int i = 0; i < N; i++) rhs[i] = -rd[i];
        for (int k = 0; k < m; k++) {
          const Row &r = R[k];
          D t = (sig * mu - (corr ? sl[k] : 0)) / w[k] - y[k];
          rhs[N - 1] -= t;
          for (int c = 0; c < r.cnt; c++) { int i = 3 * r.poly[c]; rhs[i] += t * r.gx[c]; rhs[i + 1] += t * r.gy[c]; rhs[i + 2] += t * r.gt[c]; }
        }
        for (int i = 0; i < nb; i++) {
          D tu = (sig * mu - (corr ? sbu[i] : 0)) / (cap[i] - z[i]) - yu[i], tl = (sig * mu - (corr ? sbl[i] : 0)) / (cap[i] + z[i]) - yl[i];
          rhs[i] -= tu - tl;
        }
        dz = rhs; solveChol(H, N, dz);
        for (int k = 0; k < m; k++) {
          dw[k] = -Az(R[k], dz);
          dy[k] = (sig * mu - (corr ? sl[k] : 0) - y[k] * dw[k]) / w[k] - y[k];
        }
        for (int i = 0; i < nb; i++) {
          D u = cap[i] - z[i], l = cap[i] + z[i];
          dyu[i] = (sig * mu - (corr ? sbu[i] : 0) + yu[i] * dz[i]) / u - yu[i];
          dyl[i] = (sig * mu - (corr ? sbl[i] : 0) - yl[i] * dz[i]) / l - yl[i];
        }
      };
      auto steps = [&](D &ap, D &ad) {
        ap = ad = 1e9;
        for (int k = 0; k < m; k++) { if (dw[k] < 0) ap = std::min(ap, -w[k] / dw[k]); if (dy[k] < 0) ad = std::min(ad, -y[k] / dy[k]); }
        for (int i = 0; i < nb; i++) {
          if (dz[i] > 0) ap = std::min(ap, (cap[i] - z[i]) / dz[i]); else if (dz[i] < 0) ap = std::min(ap, (cap[i] + z[i]) / -dz[i]);
          if (dyu[i] < 0) ad = std::min(ad, -yu[i] / dyu[i]);
          if (dyl[i] < 0) ad = std::min(ad, -yl[i] / dyl[i]);
        }
      };
      D ap, ad;
      direction(0, false); steps(ap, ad); ap = std::min(1.0, ap); ad = std::min(1.0, ad);
      D g2 = 0;
      for (int k = 0; k < m; k++) { g2 += (y[k] + ad * dy[k]) * (w[k] + ap * dw[k]); sl[k] = dy[k] * dw[k]; }
      for (int i = 0; i < nb; i++) {
        g2 += (yu[i] + ad * dyu[i]) * (cap[i] - z[i] - ap * dz[i]) + (yl[i] + ad * dyl[i]) * (cap[i] + z[i] + ap * dz[i]);
        sbu[i] = -dyu[i] * dz[i]; sbl[i] = dyl[i] * dz[i];
      }
      D sig = std::pow(std::max(0.0, g2 / gap), 3);
      direction(std::max(sig, 1e-8), true); steps(ap, ad);
      ap = std::min(1.0, 0.99 * ap); ad = std::min(1.0, 0.99 * ad);
      for (int i = 0; i < N; i++) z[i] += ap * dz[i];
      for (int k = 0; k < m; k++) { w[k] = R[k].G - Az(R[k], z); if (w[k] < 1e-300) w[k] = 1e-300; y[k] += ad * dy[k]; }
      for (int i = 0; i < nb; i++) { yu[i] += ad * dyu[i]; yl[i] += ad * dyl[i]; }
    }
    d.assign(z.begin(), z.end() - 1);
    for (D v : z) if (!std::isfinite(v)) { d.assign(3 * n, 0.0); return -1e9; } // no usable step
    D t = 1e9;
    for (int k = 0; k < m; k++) t = std::min(t, R[k].G - (Az(R[k], z) - z[N - 1]));
    return t;
  }
};

template <int M> struct Polisher {
  const Cover<M> &c;
  int n;
  std::vector<D> nx, ny, o;
  SmallLP lp;
  explicit Polisher(const Cover<M> &c_) : c(c_), n(c_.n), nx(c_.n * M), ny(c_.n * M), o(c_.n * M) {}

  void setLines(const D *x) {
    for (int i = 0; i < n; i++) {
      D b; int st; Dirs<M>::split(x[3 * i + 2], b, st);
      Dirs<M> t(b);
      for (int k = 0; k < M; k++) {
        int d = (st + k * (Dirs<M>::Q / M)) % Dirs<M>::Q, a = i * M + k;
        nx[a] = t.x[d]; ny[a] = t.y[d]; o[a] = nx[a] * x[3 * i] + ny[a] * x[3 * i + 1] + c.h;
      }
    }
  }
  inline D depthIn(int i, D px, D py) const {
    D m = 1e9;
    for (int k = 0; k < M; k++) { int a = i * M + k; m = std::min(m, o[a] - nx[a] * px - ny[a] * py); }
    return m;
  }

  // All vertices with value below V + window. Vertices that another polygon covers more
  // than `margin` deeper are left out. Returns V.
  D vertices(const D *x, D window, D margin, std::vector<Row> &out) {
    setLines(x);
    static thread_local std::vector<Row> raw;
    raw.clear();
    D V = 1e9;
    const D tol = 1e-10;
    const D reach = 2 * c.R + 0.12, reach2 = reach * reach;
    // `extra` <= tol marks a true vertex. Near misses within `margin` are kept as constraints:
    // a polygon only covers a point if all of its edges do, so a nearly tied edge matters too.
    D cov = 0;
    auto ok = [&](D px, D py, D G, int i, int j, int k, D &extra) {
      D low = depthIn(i, px, py);
      if (j >= 0) low = std::min(low, depthIn(j, px, py));
      if (k >= 0) low = std::min(low, depthIn(k, px, py));
      if (low < G - tol - margin) return false;
      cov = -1e9;
      for (int q = 0; q < n; q++) if (q != i && q != j && q != k) {
        D dx = px - x[3 * q], dy = py - x[3 * q + 1];
        if (dx * dx + dy * dy > (c.R + 0.1) * (c.R + 0.1)) continue;
        D e = depthIn(q, px, py) - G;
        if (e > margin) return false;
        cov = std::max(cov, e);
      }
      extra = low < G - tol ? 1 : cov;
      return true;
    };
    auto add = [&](D G, D px, D py, int cnt, const int *ln, const D *lam, D extra) {
      Row r; r.G = G; r.cnt = cnt; r.px = px; r.py = py; r.cov = cov;
      for (int e = 0; e < cnt; e++) {
        int a = ln[e], i = a / M;
        r.line[e] = a; r.poly[e] = i;
        r.gx[e] = lam[e] * nx[a]; r.gy[e] = lam[e] * ny[a];
        r.gt[e] = lam[e] * (-ny[a] * (x[3 * i] - px) + nx[a] * (x[3 * i + 1] - py));
      }
      for (int e = cnt; e < 3; e++) { r.line[e] = -1; r.poly[e] = 0; r.gx[e] = r.gy[e] = r.gt[e] = 0; }
      if (extra <= tol) V = std::min(V, G);
      raw.push_back(r);
    };
    const D cut = 0.25; // vertices deeper than this never matter
    // Weights below zero mean the vertex is not a local minimum right now. It is still a point
    // that must stay covered, and a small rotation can turn it into the minimum (typically the
    // far end of two nearly parallel edges), so it is kept as a constraint.
    const D LAM = 1.0;
    // three polygons
    static thread_local std::vector<int> nb;
    for (int i = 0; i < n; i++) {
      nb.clear();
      for (int j = i + 1; j < n; j++) { D dx = x[3 * i] - x[3 * j], dy = x[3 * i + 1] - x[3 * j + 1]; if (dx * dx + dy * dy < reach2) nb.push_back(j); }
      for (size_t p = 0; p < nb.size(); p++) for (size_t q = p + 1; q < nb.size(); q++) {
        int j = nb[p], k = nb[q];
        D dx = x[3 * j] - x[3 * k], dy = x[3 * j + 1] - x[3 * k + 1];
        if (dx * dx + dy * dy >= reach2) continue;
        for (int a = i * M; a < i * M + M; a++) for (int b = j * M; b < j * M + M; b++) {
          D ab = nx[a] * ny[b] - ny[a] * nx[b];
          for (int e = k * M; e < k * M + M; e++) {
            D be = nx[b] * ny[e] - ny[b] * nx[e], ea = nx[e] * ny[a] - ny[e] * nx[a];
            D S = ab + be + ea;
            if (std::fabs(S) < 1e-9) continue;
            D la = be / S, lb = ea / S, le = ab / S;
            if (la < -LAM || lb < -LAM || le < -LAM) continue;
            D G = la * o[a] + lb * o[b] + le * o[e];
            if (G > cut || G > V + window) continue;
            // point where the three depths agree, from the best conditioned pair
            D px, py;
            D A = std::fabs(ab), B = std::fabs(be), Cc = std::fabs(ea);
            auto solve = [&](int u, int v, D det) { D r1 = o[u] - G, r2 = o[v] - G; px = (r1 * ny[v] - r2 * ny[u]) / det; py = (nx[u] * r2 - nx[v] * r1) / det; };
            if (A >= B && A >= Cc) solve(a, b, ab); else if (B >= Cc) solve(b, e, be); else solve(e, a, ea);
            if (!insideK(px, py, 1e-9)) continue;
            D ex;
            if (!ok(px, py, G, i, j, k, ex)) continue;
            int ln[3] = {a, b, e}; D lam[3] = {la, lb, le};
            add(G, px, py, 3, ln, lam, ex);
          }
        }
      }
    }
    // two polygons on the container boundary
    for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) {
      D dx = x[3 * i] - x[3 * j], dy = x[3 * i + 1] - x[3 * j + 1];
      if (dx * dx + dy * dy >= reach2) continue;
      for (int a = i * M; a < i * M + M; a++) for (int b = j * M; b < j * M + M; b++) {
        D ux = nx[a] - nx[b], uy = ny[a] - ny[b], v = o[a] - o[b];
        auto tryPoint = [&](D px, D py, D tx, D ty) {
          D da = nx[a] * tx + ny[a] * ty, db = nx[b] * tx + ny[b] * ty, den = da - db;
          if (std::fabs(den) < 1e-9) return;
          D la = -db / den, lb = da / den;
          if (la < -LAM || lb < -LAM) return;
          D G = o[a] - nx[a] * px - ny[a] * py;
          if (G > cut || G > V + window) return;
          D ex;
          if (!ok(px, py, G, i, j, -1, ex)) return;
          int ln[2] = {a, b}; D lam[2] = {la, lb};
          add(G, px, py, 2, ln, lam, ex);
        };
        if (c.K.kind == CIRCLE) {
          D u2 = ux * ux + uy * uy; if (u2 < 1e-18) continue;
          D d0 = v / u2, disc = c.K.size * c.K.size - v * v / u2;
          if (disc < 0) continue;
          D q = std::sqrt(disc / u2);
          for (int sg = -1; sg <= 1; sg += 2) { D px = ux * d0 - sg * uy * q, py = uy * d0 + sg * ux * q; tryPoint(px, py, -py / c.K.size, px / c.K.size); }
        } else for (int e = 0; e < c.K.m; e++) {
          D tx = -c.K.ny[e], ty = c.K.nx[e], den = ux * tx + uy * ty;
          if (std::fabs(den) < 1e-12) continue;
          D t = (v - c.K.H[e] * (ux * c.K.nx[e] + uy * c.K.ny[e])) / den;
          if (std::fabs(t) > c.K.len[e] / 2 + 1e-9) continue;
          tryPoint(c.K.H[e] * c.K.nx[e] + t * tx, c.K.H[e] * c.K.ny[e] + t * ty, tx, ty);
        }
      }
    }
    // one polygon: container corners, or the point of the circle farthest along an edge normal
    for (int i = 0; i < n; i++) for (int a = i * M; a < i * M + M; a++) {
      auto tryOne = [&](D px, D py) {
        D G = o[a] - nx[a] * px - ny[a] * py;
        if (G > cut || G > V + window) return;
        D ex;
        if (!ok(px, py, G, i, -1, -1, ex)) return;
        int ln[1] = {a}; D lam[1] = {1};
        add(G, px, py, 1, ln, lam, ex);
      };
      if (c.K.kind == CIRCLE) tryOne(c.K.size * nx[a], c.K.size * ny[a]);
      else for (int e = 0; e < c.K.m; e++) tryOne(c.K.vx[e], c.K.vy[e]);
    }
    out.clear();
    for (auto &r : raw) if (r.G <= V + window) out.push_back(r);
    return V;
  }
  bool insideK(D px, D py, D eps) const {
    if (c.K.kind == CIRCLE) return px * px + py * py <= c.K.size * c.K.size + eps;
    for (int e = 0; e < c.K.m; e++) if (c.K.nx[e] * px + c.K.ny[e] * py > c.K.H[e] + eps) return false;
    return true;
  }

  // A point is covered as soon as ONE polygon covers it. Where another polygon covers a critical
  // point just as well, the linear program asks for both, and can believe it is stuck. This
  // step drops such demands: strictly redundant ones always, exact ties by the toss of a coin.
  // The true value decides whether the step is kept, so nothing can go wrong by guessing.
  static void relaxTies(std::vector<Row> &R, Rng &r, D keepTies) {
    size_t k = 0;
    for (size_t i = 0; i < R.size(); i++) if (R[i].cov < -1e-9 || (R[i].cov < 1e-9 && r.u() < keepTies)) R[k++] = R[i];
    R.resize(k);
  }

  // Maximise V from x. Returns V; x is updated. `quitBelow`: give up when the size this
  // could plausibly reach stays under it.
  D run(std::vector<D> &x, int maxit = 60, D rho0 = 0.02, D quitBelow = 0, int escapes = 0) {
    D V = climb(x, maxit, rho0, quitBelow);
    static thread_local Rng coin(2026);
    std::vector<Row> R; std::vector<D> d, y;
    for (int t = 0; t < escapes; t++) {
      static const D step[5] = {3e-3, 3e-4, 1e-3, 1e-2, 1e-4};
      D rho = step[t % 5];
      vertices(x.data(), 4 * rho, 2 * rho, R);
      relaxTies(R, coin, t < 5 ? 0.0 : 0.5);
      if (R.empty()) continue;
      if (lp.solve(R, n, rho, d) < -1e8) continue;
      y = x; for (int i = 0; i < 3 * n; i++) y[i] += d[i];
      D V2 = climb(y, maxit, rho, 0);
      if (V2 > V + 1e-10 && V2 < 1e8) { x = y; V = V2; t = -1; }
    }
    return V;
  }
  D climb(std::vector<D> &x, int maxit, D rho0, D quitBelow) {
    std::vector<Row> R, R2;
    std::vector<D> d, y;
    D rho = rho0;
    D V = vertices(x.data(), 4 * rho, 2 * rho, R);
    int slow = 0;
    for (int it = 0; it < maxit; it++) {
      if (R.empty()) break;
      D tau = lp.solve(R, n, rho, d);
      if (tau < -1e8) break;
      D pred = tau - V;
      if (quitBelow > 0 && it >= 6 && sizeOf(V + 6 * std::max(pred, 0.0) + 1e-4) < quitBelow) break;
      if (pred < 1e-13) { rho *= 0.1; if (rho < 1e-11) break; V = vertices(x.data(), 4 * rho + 1e-12, 2 * rho + 1e-12, R); continue; }
      y = x; for (int i = 0; i < 3 * n; i++) y[i] += d[i];
      D V2 = vertices(y.data(), 4 * rho, 2 * rho, R2);
      D ratio = (V2 - V) / pred;
      if (ratio > 0.05) {
        slow = V2 - V < 1e-12 ? slow + 1 : 0;
        x = y; V = V2;
        if (ratio > 0.6) rho = std::min(rho * 2, 0.1); else if (ratio < 0.25) rho *= 0.5;
        if (slow > 4) break;
      } else rho *= 0.3;
      if (rho < 1e-12) break;
      V = vertices(x.data(), 4 * rho + 1e-12, 2 * rho + 1e-12, R);
    }
    return V;
  }
  D sizeOf(D V) const { return c.K.size * c.h / (c.h - V); }
};
