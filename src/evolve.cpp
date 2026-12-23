// evolve.cpp - genetic search with cut-and-splice crossover.
//
//   evolve <shape 3|4> <container 3|4|0> <n> <known size> <seconds> <seed> <outfile> [report above] [symmetry] [start file]
//
// A population of coverings is kept. A child takes the polygons on one side of a random cut
// from one parent and the rest from another parent, which is first turned or mirrored by a
// random symmetry of the container. The child is relaxed, improved by a short local search,
// and replaces the most similar or the worst member. Symmetries: none, c<k>.
#include "ils.hpp"

template <int M> struct Evolve : Search<M> {
  typedef Search<M> B;
  using B::n; using B::kind; using B::known; using B::r; using B::m; using B::S; using B::best;
  struct Ind { std::vector<D> z; D s; };
  std::vector<Ind> pop;
  Evolve(int n_, Kind k, D t, uint64_t seed, std::string o, double mr) : B(n_, k, t, seed, o, mr) {}

  // a random symmetry of the container applied to the representatives
  void turn(std::vector<D> &z) {
    int k = kind == CIRCLE ? 0 : (int)kind; // quarter turns, third turns or half turns
    D a = kind == CIRCLE ? r.u(0, 2 * PI) : 2 * PI * r.i(k) / k;
    bool flip = r.u() < 0.5;
    D ax = kind == TRIANGLE ? PI / 2 : 0; // a mirror line of the container
    for (int i = 0; i < m; i++) {
      D x = z[3 * i], y = z[3 * i + 1], t = z[3 * i + 2];
      if (flip) { D c = std::cos(2 * ax), s = std::sin(2 * ax), X = c * x + s * y, Y = s * x - c * y; x = X; y = Y; t = 2 * ax - t; }
      D c = std::cos(a), s = std::sin(a);
      z[3 * i] = c * x - s * y; z[3 * i + 1] = s * x + c * y; z[3 * i + 2] = t + a;
    }
    if (flip && M == 3) {} // normals of a triangle map to normals under a mirror, nothing to add
  }

  std::vector<D> splice(const std::vector<D> &a, std::vector<D> b) {
    turn(b);
    D al = r.u(0, 2 * PI), ux = std::cos(al), uy = std::sin(al);
    int cutType = this->symName == "none" ? (r.u() < 0.7 ? 0 : 1 + r.i(2)) : (this->symName == "c2" ? 1 + r.i(2) : 2);
    auto key = [&](const std::vector<D> &z, int i) {
      D x = z[3 * i], y = z[3 * i + 1];
      if (cutType == 0) return x * ux + y * uy;
      if (cutType == 1) return std::fabs(x * ux + y * uy);
      return std::hypot(x, y);
    };
    std::vector<int> ia, ib;
    for (int i = 0; i < m; i++) if (S.type[i] == 0) { ia.push_back(i); ib.push_back(i); }
    std::sort(ia.begin(), ia.end(), [&](int p, int q) { return key(a, p) < key(a, q); });
    std::sort(ib.begin(), ib.end(), [&](int p, int q) { return key(b, p) < key(b, q); });
    int f = (int)ia.size(), take = std::max(1, std::min(f - 1, (int)std::lround(f * r.u(0.2, 0.8))));
    std::vector<D> c = a;
    for (int q = take; q < f; q++) for (int e = 0; e < 3; e++) c[3 * ia[q] + e] = b[3 * ib[q] + e];
    return c;
  }

  // Representatives of a covering that has a half-turn symmetry. False if it has none.
  bool halve(std::vector<D> &x) {
    std::vector<char> used(n, 0); std::vector<D> z; std::vector<D> mid;
    for (int i = 0; i < n; i++) if (!used[i]) {
      int b = -1; D bd = 1e-3;
      for (int j = 0; j < n; j++) if (!used[j]) {
        D d = std::hypot(x[3 * i] + x[3 * j], x[3 * i + 1] + x[3 * j + 1]) + std::fabs(std::remainder(x[3 * i + 2] - x[3 * j + 2] - PI, 2 * PI / M));
        if (d < bd) { bd = d; b = j; }
      }
      if (b < 0) return false;
      used[i] = used[b] = 1;
      std::vector<D> &to = b == i ? mid : z;
      to.push_back(b == i ? 0 : x[3 * i]); to.push_back(b == i ? 0 : x[3 * i + 1]); to.push_back(x[3 * i + 2]);
    }
    z.insert(z.end(), mid.begin(), mid.end());
    if ((int)z.size() != 3 * m || (int)mid.size() / 3 != n % 2) return false;
    x = z; return true;
  }

  // a few rounds of local search from z
  D improve(std::vector<D> &z, D s, int rounds) {
    std::vector<D> cur = z, y, uq; D sc = s;
    D T = known * 0.0015;
    int fail = 0;
    while (fail < rounds) {
      y = cur;
      Cover<M> c(n, Container(kind, sc));
      this->move(y, c, uq);
      D aim = sc * (1 + 0.012 * r.u() * r.u()), f = aim / sc;
      for (int i = 0; i < m; i++) { y[3 * i] *= f; if (S.type[i] == 0) y[3 * i + 1] *= f; }
      this->hopeful = s - 0.2 * T;
      D v = this->descend(y, aim, sc - 4 * T, 200);
      if (v > s + 1e-9) { s = v; z = y; if (v > s + 1e-6) fail = 0; } else fail++;
      if (v > sc - T * -std::log(r.u() + 1e-12) * 0.35) { cur = y; sc = v; }
    }
    return s;
  }

  bool insert(const std::vector<D> &z, D s, size_t cap) {
    for (auto &p : pop) if (std::fabs(p.s - s) < 3e-7) return false; // same covering, or as good as
    if (pop.size() < cap) { pop.push_back({z, s}); return true; }
    size_t w = 0; for (size_t i = 1; i < pop.size(); i++) if (pop[i].s < pop[w].s) w = i;
    if (s <= pop[w].s) return false;
    pop[w] = {z, s};
    return true;
  }

  void run(double seconds) {
    long kids = 0;
    while (now() - this->t0 < seconds) {
      this->chooseSym();
      this->hopeful = 1e9;
      pop.clear();
      size_t cap = 14 + r.i(12);
      std::vector<D> y(3 * m), uq;
      if (!this->pool.empty() && (this->symName == "none" || this->symName == "c2")) for (auto &p : this->pool) {
        std::vector<D> z = p; for (int i = 0; i < n; i++) { z[3 * i] *= known; z[3 * i + 1] *= known; }
        if (this->symName == "c2" && !halve(z)) continue;
        D s = this->descend(z, known, 0, 200); if (s > 0) insert(z, s, cap);
      }
      int tries = 0;
      while (pop.size() < cap && now() - this->t0 < seconds && (tries++ < 3 * (int)cap || pop.size() < 3)) {
        D s = known * r.u(0.99, 1.03);
        Cover<M> c(n, Container(kind, s));
        for (int i = 0; i < m; i++) this->randomRep(i, c, y);
        D v = this->descend(y, s, 0, 250);
        if (v == 0) continue;
        v = improve(y, v, 25 + n);
        if (insert(y, v, cap)) this->report(this->full(y), v);
      }
      D top = 0; int stale = 0;
      while (stale < 60 + 12 * (int)cap && now() - this->t0 < seconds) {
        auto pick = [&]() { size_t a = r.i((int)pop.size()), b = r.i((int)pop.size()); return pop[a].s > pop[b].s ? a : b; };
        size_t a = pick(), b = pick();
        std::vector<D> c;
        if (r.u() < 0.75) c = splice(pop[a].z, pop[b].z); else { c = pop[a].z; Cover<M> K(n, Container(kind, pop[a].s)); this->move(c, K, uq); if (r.u() < 0.5) this->move(c, K, uq); }
        D s0 = std::max(pop[a].s, pop[b].s) * r.u(1.0, 1.012);
        this->hopeful = 0; for (auto &p : pop) this->hopeful = std::max(this->hopeful, p.s - 0.0004 * known);
        D v = this->descend(c, s0, 0, 250); kids++;
        if (v == 0) { stale++; continue; }
        D worst = 1e9; for (auto &p : pop) worst = std::min(worst, p.s);
        if (v > worst - 0.01 * known) v = improve(c, v, 6 + n / 3);
        insert(c, v, cap);
        if (v > top + 1e-7) { top = v; stale = 0; this->report(this->full(c), v); } else stale++;
      }
      std::printf("[%7.1fs] population done: top %.9f\n", now() - this->t0, top); std::fflush(stdout);
    }
    std::printf("[%7.1fs] done n=%d sym=%s best=%.9f %+.2e children=%ld polishes=%ld (%ld rejected for a hole)\n", now() - this->t0, n, this->symName.c_str(), best, best - known, kids, this->polishes, this->holes);
  }
};

int main(int argc, char **argv) {
  if (argc < 8) { std::fprintf(stderr, "usage: evolve shape container n known seconds seed outfile [report above] [symmetry] [start file]\n"); return 1; }
  int M = atoi(argv[1]); Kind k = (Kind)atoi(argv[2]); int n = atoi(argv[3]);
  D t = atof(argv[4]); double sec = atof(argv[5]); uint64_t seed = strtoull(argv[6], 0, 10);
  double mr = argc > 8 ? atof(argv[8]) : 0;
  std::string sym = argc > 9 ? argv[9] : "none";
  std::vector<std::vector<D>> pool;
  if (argc > 10) {
    std::ifstream f(argv[10]); std::string line;
    while (std::getline(f, line)) {
      std::istringstream is(line); int mm, kk, nn; D s; is >> mm >> kk >> nn >> s;
      if (mm != M || kk != (int)k || nn != n) continue;
      std::vector<D> x(3 * n); for (auto &v : x) is >> v;
      for (int i = 0; i < n; i++) { x[3 * i] /= s; x[3 * i + 1] /= s; }
      pool.push_back(x);
    }
  }
  if (getenv("RECT")) sscanf(getenv("RECT"), "%lfx%lf", &rectA, &rectB); // proportions for container 2, such as RECT=3x4
  auto go = [&](auto &s) { if (getenv("MAXALIGNED")) s.maxAligned = atoi(getenv("MAXALIGNED")); s.openSides = getenv("OPENSIDES") != nullptr; if (getenv("AVOID")) s.avoid = atof(getenv("AVOID")); if (getenv("AVOIDTOL")) s.avoidTol = atof(getenv("AVOIDTOL")); s.pool = pool; s.symName = sym; s.run(sec); };
  if (M == 4) { Evolve<4> s(n, k, t, seed, argv[7], mr); go(s); } else { Evolve<3> s(n, k, t, seed, argv[7], mr); go(s); }
}
