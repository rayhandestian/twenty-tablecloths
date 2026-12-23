// ils.hpp - iterated local search for coverings (used by search.cpp and evolve.cpp).
//
// Each round moves one or a few polygons, shrinks the uncovered area at a slightly too large
// container, and polishes the result to a true local optimum. The size of that optimum
// decides whether the move is kept.
#pragma once
#include "sym.hpp"
#include <chrono>
#include <fstream>
#include <sstream>
#include <string>

static double now() {
  return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

template <int M> struct Search {
  int n;
  Kind kind;
  D known;
  Rng r;
  std::string out;
  double best = 0, minReport = 0, avoid = 0, avoidTol = 2e-6;
  int maxAligned = 1000;
  bool openSides = false;
  long mins = 0, polishes = 0, holes = 0;
  double t0;
  std::vector<std::vector<D>> pool; // optional starting coverings, stored at size 1
  std::string symName = "none";
  Sym S;
  int m = 0; // number of representatives
  std::vector<D> tried; // sizes where the escape found nothing
  D hopeful = 1e9; // sizes above this get the extra escape attempts, which are slow
  Search(int n_, Kind k, D t, uint64_t seed, std::string o, double mr) : n(n_), kind(k), known(t), r(seed), out(o), minReport(mr) { t0 = now(); }

  void report(const std::vector<D> &x, D s) {
    if (s <= best + 1e-9) return;
    bool show = s > best + 1e-6;
    best = s;
    if (show) {
      std::printf("[%7.1fs] n=%d size=%.9f %+.2e  (minimisations %ld, polishes %ld)\n", now() - t0, n, s, s - known, mins, polishes);
      std::fflush(stdout);
    }
    if (s < minReport) return;
    FILE *f = std::fopen(out.c_str(), "a");
    std::fprintf(f, "%d %d %d %.15f", M, (int)kind, n, s);
    for (int i = 0; i < 3 * n; i++) std::fprintf(f, " %.17g", x[i]);
    std::fprintf(f, "\n");
    std::fclose(f);
  }

  void chooseSym() {
    if (symName == "none") S = Sym::plain(n);
    else if (symName[0] == 'c') {
      int k = std::atoi(symName.c_str() + 1);
      S = Sym::cyclic(k, n / k, n % k == 1);
    } else {
      D al = std::atof(symName.c_str() + 1) * PI / 180;
      int most = (int)(1.6 * std::sqrt((D)n)) + 1, on;
      do on = r.i(most + 1); while ((n - on) % 2 || on > n);
      S = Sym::mirror(al, (n - on) / 2, on, M, r);
    }
    m = S.reps();
  }

  // Minimise the uncovered area at size s, then polish. Returns the covered size, z scaled to it.
  D descend(std::vector<D> &z, D s, D need, int maxit) {
    Cover<M> c(n, Container(kind, s));
    D E = minimizeSym(c, S, z, maxit, 1e-12); mins++;
    // rough size this could reach: an uncovered area E spread along the seams
    if (E > 0.035 * std::pow(c.K.area(), 0.75)) return 0;
    // A table that is covered very deeply has no critical points nearby: enlarge it and go on.
    D size = s;
    for (int round = 0;; round++) {
      Cover<M> now_(n, Container(kind, size));
      Polisher<M> p(now_); polishes++;
      D V = polishSym(p, S, z, 60, 0.03, need), deep = 0.3 * now_.h;
      D next = p.sizeOf(std::min(V, deep)), f = next / size;
      for (int i = 0; i < m; i++) { z[3 * i] *= f; if (S.type[i] == 0) z[3 * i + 1] *= f; }
      size = next;
      if (V <= deep) break;
      if (round > 12) return 0;
    }
    if (!(size > 0)) return 0;
    bool known_ = false; // the escape was tried on this optimum before
    for (D t : tried) if (std::fabs(t - size) < 2e-9) known_ = true;
    if (size > hopeful && !known_) { // worth a closer look: try to escape false standstills
      Cover<M> now_(n, Container(kind, size));
      Polisher<M> p(now_);
      D next = p.sizeOf(std::min(polishSym(p, S, z, 30, 3e-3, 0, 5), 0.3 * now_.h)), f = next / size;
      for (int i = 0; i < m; i++) { z[3 * i] *= f; if (S.type[i] == 0) z[3 * i + 1] *= f; }
      if (next < size + 1e-9) { if (tried.size() < 64) tried.push_back(size); else tried[polishes % 64] = size; }
      size = next;
    }
    // The polish only watches gaps between nearby polygons. The area sees every hole.
    Cover<M> chk(n, Container(kind, size * (1 - 1e-8)));
    std::vector<D> x = full(z);
    if (!(chk.eval(x.data(), nullptr) <= 1e-10)) { holes++; return 0; } // written so that NaN fails too
    if (openSides && (kind == SQUARE || kind == RECT) && M == 4 && blockedLine(x, size)) return 0;
    if (maxAligned < n) { // cap on squares parallel to the container, to keep the search off the plain grid
      int al = 0;
      for (int i = 0; i < n; i++) if (std::fabs(std::remainder(x[3 * i + 2], PI / 2)) < 0.03) al++;
      if (al > maxAligned) return 0;
    }
    if (avoid > 0 && std::fabs(size - avoid) < avoidTol) return 0; // e.g. the plain grid
    return size;
  }
  // A segment longer than k cannot be covered by k straight unit squares. True if some line
  // across this covering, parallel to a side, relies on straight squares only and on no more
  // than k of them. Such a covering is stuck at size k at best.
  bool blockedLine(const std::vector<D> &x, D size) {
    const D wide = kind == RECT ? rectA * size : size, high = kind == RECT ? rectB * size : size;
    if (kind == SQUARE ? size > std::floor(size + 0.5) + 1e-9 || size < std::floor(size + 0.5) - 0.08 : size > 1 + 1e-9) return false;
    std::vector<D> cs(n), sn(n); std::vector<char> straight(n), used(n);
    for (int i = 0; i < n; i++) { cs[i] = std::cos(x[3 * i + 2]); sn[i] = std::sin(x[3 * i + 2]); straight[i] = std::fabs(std::remainder(x[3 * i + 2], PI / 2)) <= 0.06; }
    for (int dir = 0; dir < 2; dir++) {
      const D along = dir ? high : wide, across = dir ? wide : high;
      const int k = (int)std::floor(along + 0.5), J = 5 * (int)std::floor(across + 0.5), Q = 9 * k;
      for (int j = 0; j <= J; j++) {
      D off = ((D)j / J - 0.5) * across * 0.9999;
      std::fill(used.begin(), used.end(), 0);
      bool free = false; int cnt = 0, last = -1;
      for (int q = 0; q <= Q && !free; q++) {
        D t = ((D)q / Q - 0.5) * along * 0.9999, px = dir ? off : t, py = dir ? t : off;
        auto depth = [&](int i) {
          D dx = px - x[3 * i], dy = py - x[3 * i + 1];
          return 0.5 - std::max(std::fabs(cs[i] * dx + sn[i] * dy), std::fabs(-sn[i] * dx + cs[i] * dy));
        };
        if (last >= 0 && depth(last) > -0.02) continue; // same straight square still covers
        int bi = -1; D bd = -0.02;
        for (int i = 0; i < n; i++) if (straight[i]) { D d = depth(i); if (d > bd) { bd = d; bi = i; } }
        if (bi < 0) free = true; // needs a tilted square here
        else { last = bi; if (!used[bi]) { used[bi] = 1; cnt++; } }
      }
      if (!free && cnt <= k) return true;
    } }
    return false;
  }
  void randomRep(int i, const Cover<M> &c, std::vector<D> &z) {
    D px, py; c.K.sample(r, px, py);
    z[3 * i + 2] = r.u(0, 2 * PI / M);
    if (S.type[i] == 0) { z[3 * i] = px; z[3 * i + 1] = py; }
    else if (S.type[i] == 1) z[3 * i] = z[3 * i + 1] = 0;
    else { z[3 * i] = px * S.ux[i] + py * S.uy[i]; z[3 * i + 1] = 0; if (r.u() < 0.5) S.fix[i] += PI / M; }
  }
  std::vector<D> full(const std::vector<D> &z) { std::vector<D> x(3 * n); S.expand(z.data(), x.data()); return x; }

  void move(std::vector<D> &y, const Cover<M> &c, std::vector<D> &uq) {
    D a = r.u();
    if (a < 0.62) {
      // take a polygon that contributes little and drop it somewhere else
      int times = r.u() < 0.75 ? 1 : 2;
      for (int q = 0; q < times; q++) {
        if (q == 0) { std::vector<D> x = full(y); c.uniqueArea(x.data(), 0, uq); }
        int v = r.i(n);
        for (int k = 0; k < 2; k++) { int w = r.i(n); if (uq[w] < uq[v]) v = w; }
        randomRep(S.im[v].rep, c, y);
      }
    } else if (a < 0.85) {
      // shake a neighbourhood
      D px, py, rad = r.u(0.6, 1.5), sg = r.u(0.1, 0.5);
      c.K.sample(r, px, py);
      std::vector<D> x = full(y); std::vector<char> hit(m, 0);
      for (int i = 0; i < n; i++) if (std::hypot(x[3 * i] - px, x[3 * i + 1] - py) < rad) hit[S.im[i].rep] = 1;
      for (int i = 0; i < m; i++) if (hit[i]) { y[3 * i] += sg * r.gauss(); y[3 * i + 1] += sg * r.gauss(); y[3 * i + 2] += 1.5 * sg * r.gauss(); }
    } else {
      D sg = 0.03 * std::exp(r.u(0, 1.8));
      for (int i = 0; i < 3 * m; i++) y[i] += sg * r.gauss();
    }
  }

  void run(double seconds) {
    std::vector<D> cur, y, uq;
    while (now() - t0 < seconds) {
      chooseSym();
      hopeful = 1e9;
      cur.assign(3 * m, 0); y = cur;
      D sc = 0;
      if (!pool.empty() && r.u() < 0.7) {
        cur = pool[r.i((int)pool.size())];
        for (int i = 0; i < n; i++) { cur[3 * i] *= known; cur[3 * i + 1] *= known; }
        sc = descend(cur, known, 0, 200);
      }
      std::vector<D> fixBest = S.fix;
      for (int k = 0; k < 12 && sc == 0; k++) {
        D s = known * r.u(0.99, 1.03);
        Cover<M> c(n, Container(kind, s));
        for (int i = 0; i < m; i++) randomRep(i, c, y);
        D v = descend(y, s, 0, 250);
        if (v > sc) { sc = v; cur = y; fixBest = S.fix; }
      }
      if (sc == 0) continue;
      S.fix = fixBest;
      D sb = sc;
      report(full(cur), sb);
      int fail = 0, limit = 60 + 25 * m;
      D T = known * 0.0025 * std::exp(r.u(-1.2, 0.8));
      while (fail < limit && now() - t0 < seconds) {
        y = cur; std::vector<D> keep = S.fix;
        Cover<M> c(n, Container(kind, sc));
        move(y, c, uq);
        D aim = sc * (1 + 0.012 * r.u() * r.u()), f = aim / sc;
        for (int i = 0; i < m; i++) { y[3 * i] *= f; if (S.type[i] == 0) y[3 * i + 1] *= f; }
        hopeful = sb - 0.2 * T;
        D v = descend(y, aim, sc - 4 * T, 200);
        if (v > sb + 1e-9) { if (v > sb + 1e-6) fail = 0; sb = v; report(full(y), sb); } else fail++;
        if (v > sc - T * -std::log(r.u() + 1e-12) * 0.35) { cur = y; sc = v; } else S.fix = keep;
      }
    }
    std::printf("[%7.1fs] done n=%d sym=%s best=%.9f %+.2e minimisations=%ld polishes=%ld (%ld rejected for a hole)\n", now() - t0, n, symName.c_str(), best, best - known, mins, polishes, holes);
  }
};
