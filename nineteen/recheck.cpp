// A second, separately written check of statement (B) of PROOF.md: no open unit square that is
// allowed in a case has a score above `cap`. Shares no code with checker.cpp.
//
//   recheck <input written by recheck.py> <threads>
//
// Everything that decides the outcome is a 64-bit integer: weights, penalties and coordinates.
// Floating point only chooses tilts and measures how far apart they are, and that is rounded up.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <thread>
#include <vector>
typedef int64_t I;
typedef __int128 J;

struct Point { int x, y; I w; };                 // from the middle of the square, in units of 1/(2m)
struct Class { I penalty; std::vector<char> in; };   // in[(range * cells + a) * cells + b]
static int unit, cells, perUnit, ranges;         // unit = 2m = one side of a unit square
static std::vector<Point> P;
static std::vector<Class> K;
static std::vector<double> rangeEnd;             // tan(tilt/2) at the ends of the tilt ranges (exact in binary)
static I cap;

// Largest total of the first j entries, for j = 1, 2, ..., while single entries change.
struct Prefix {
  int n = 0; std::vector<I> sum, top;
  void reset(int k) { n = 1; while (n < k) n <<= 1; sum.assign(2 * n, 0); top.assign(2 * n, 0); }
  void add(int i, I w) {
    i += n; sum[i] += w; top[i] = sum[i];
    while (i >>= 1) { I l = sum[2 * i]; sum[i] = l + sum[2 * i + 1]; top[i] = std::max(top[2 * i], l + top[2 * i + 1]); }
  }
};

struct Sweeper {
  // The orders of the points by u and by v hardly change from one tilt to the next, so they are kept.
  std::vector<int> byU, byV; std::vector<I> u, v; Prefix T;
  struct Event { I at; int lo, hi; I w; };
  std::vector<Event> ev; std::vector<int> lowRank, highRank, keep; std::vector<I> cutV;
  struct Box { I a0, a1, b0, b1, w; }; std::vector<Box> boxes;

  static void resort(std::vector<int> &o, const std::vector<I> &key) {
    size_t moves = 0, limit = 6 * o.size();
    for (size_t i = 1; i < o.size(); i++) {
      int e = o[i]; I k = key[e]; size_t j = i;
      while (j && key[o[j - 1]] > k) { o[j] = o[j - 1]; j--; }
      o[j] = e; moves += i - j;
      if (moves > limit) { std::sort(o.begin(), o.end(), [&](int a, int b) { return key[a] < key[b]; }); return; }
    }
  }
  static I roundUp(double t) { return (I)std::ceil(t * (1 + 1e-9)) + 4; }

  // Tilt with tan(tilt/2) = p/q. Squares of side 1 + grow, open. A penalty is charged only where every
  // cell within `margin` of the centre (in both coordinates) belongs to the class. Only centres with
  // both coordinates above -margin are tried, which is enough because of the quarter turns.
  I heaviest(I p, I q, double grow, double margin, int range) {
    const I c = q * q - p * p, s = 2 * p * q, r = q * q + p * p, side = r * unit;      // side = length 1
    const I len = side + (grow > 0 ? roundUp(grow * (double)side) : 0), mar = roundUp(margin * (double)side);
    const size_t N = P.size();
    if (byU.empty()) { for (size_t i = 0; i < N; i++) byU.push_back(i); byV = byU; u.resize(N); v.resize(N); lowRank.resize(N); highRank.resize(N); }
    for (size_t i = 0; i < N; i++) { u[i] = c * P[i].x + s * P[i].y; v[i] = c * P[i].y - s * P[i].x; }
    resort(byU, u); resort(byV, v);
    // (a,b) = lower left corner, doubled so that the centre 2a + len stays whole. Start of the search:
    const I start = -len - 2 * mar - 2;                                                // in doubled units
    auto useful = [&](int i) { return 2 * u[i] > start && 2 * v[i] > start; };
    // penalties as boxes for (2a, 2b)
    boxes.clear();
    auto cellEdge = [&](int j) { return (J)side * (2 * j - cells); };                  // 2 * perUnit * coordinate of edge j
    // smallest doubled corner whose centre is at least edge j + shift, and largest whose centre is at most that
    auto atLeast = [&](int j, I shift) { J z = cellEdge(j) + (J)2 * perUnit * shift; J f = z / perUnit; if (f * perUnit < z) f++; return (I)(f - len); };
    auto atMost = [&](int j, I shift) { J z = cellEdge(j) + (J)2 * perUnit * shift; J f = z / perUnit; if (f * perUnit > z) f--; return (I)(f - len); };
    for (auto &k : K) if (k.penalty) {
      const char *in = &k.in[(size_t)range * cells * cells];
      // centres strictly between edge a and edge a+1, away from both by the margin; or near edge a
      for (int near = 0; near < 2; near++) for (int a = near; a < cells; a++) {
        I x0 = near ? atMost(a, -mar) : atLeast(a, mar), x1 = near ? atLeast(a, mar) : atMost(a + 1, -mar);
        if (x1 <= start || x0 >= x1) continue;
        for (int b = 0; b < cells;) {
          auto ok = [&](int z) { return in[a * cells + z] && (!near || in[(a - 1) * cells + z]); };
          if (!ok(b)) { b++; continue; }
          int e = b; while (e < cells && ok(e)) e++;
          I y0 = std::max(start, atLeast(b, mar)), y1 = atMost(e, -mar);
          if (y0 < y1) boxes.push_back({std::max(start, x0), x1, y0, y1, -k.penalty});
          b = e;
        }
      }
    }
    // elementary intervals for 2b
    cutV.clear(); keep.clear();
    for (int i : byV) if (useful(i)) keep.push_back(i);
    { // merge the sorted lists max(start, 2v - 2len) and 2v
      size_t i = 0, j = 0;
      auto lo = [&](size_t z) { return std::max(start, 2 * (v[keep[z]] - len)); };
      while (j < keep.size()) {
        if (i < keep.size() && lo(i) <= 2 * v[keep[j]]) cutV.push_back(lo(i++)); else cutV.push_back(2 * v[keep[j++]]);
      }
    }
    if (!boxes.empty()) { size_t z = cutV.size(); for (auto &b : boxes) { cutV.push_back(b.b0); cutV.push_back(b.b1); } std::sort(cutV.begin() + z, cutV.end()); std::inplace_merge(cutV.begin(), cutV.begin() + z, cutV.end()); }
    cutV.erase(std::unique(cutV.begin(), cutV.end()), cutV.end());
    { size_t a = 0, b = 0; for (int i : keep) { I l = std::max(start, 2 * (v[i] - len)); while (cutV[a] < l) a++; while (cutV[b] < 2 * v[i]) b++; lowRank[i] = a; highRank[i] = b; } }
    auto rank = [&](I z) { return (int)(std::lower_bound(cutV.begin(), cutV.end(), z) - cutV.begin()); };
    // events in 2a: a point counts for 2u - 2len < 2a < 2u
    ev.clear(); keep.clear(); for (int i : byU) if (useful(i)) keep.push_back(i);
    { size_t i = 0, j = 0; auto in = [&](size_t z) { return std::max(start, 2 * (u[keep[z]] - len)); };
      while (j < keep.size()) {
        if (i < keep.size() && in(i) <= 2 * u[keep[j]]) { int e = keep[i]; ev.push_back({in(i), lowRank[e], highRank[e], P[e].w}); i++; }
        else { int e = keep[j]; ev.push_back({2 * u[e], lowRank[e], highRank[e], -P[e].w}); j++; }
      } }
    if (!boxes.empty()) {
      size_t z = ev.size(); auto less = [](const Event &a, const Event &b) { return a.at < b.at; };
      for (auto &b : boxes) { int l = rank(b.b0), h = rank(b.b1); ev.push_back({b.a0, l, h, b.w}); ev.push_back({b.a1, l, h, -b.w}); }
      std::sort(ev.begin() + z, ev.end(), less); std::inplace_merge(ev.begin(), ev.begin() + z, ev.end(), less);
    }
    T.reset(cutV.size() + 1); I best = 0;
    for (size_t i = 0; i < ev.size();) {
      I at = ev[i].at;
      for (; i < ev.size() && ev[i].at == at; i++) if (ev[i].lo < ev[i].hi) { T.add(ev[i].lo, ev[i].w); T.add(ev[i].hi, -ev[i].w); }
      if (i < ev.size()) best = std::max(best, T.top[1]);                // corners strictly between two events
    }
    return best;
  }
};

#ifndef RECHECK_LIBRARY
struct Exact { double lo, hi; I p, q; };
int main(int argc, char **argv) {
  if (argc < 3) return 2;
  FILE *f = fopen(argv[1], "r"); if (!f) return 2;
  int threads = atoi(argv[2]), n, k; long long z; double from, step;
  auto need = [](bool ok) { if (!ok) { puts("bad input"); exit(2); } };
  need(fscanf(f, "%d %d %d %d", &unit, &cells, &perUnit, &ranges) == 4);
  for (int i = 0; i <= ranges; i++) { double e; need(fscanf(f, "%lf", &e) == 1); rangeEnd.push_back(e); }
  need(fscanf(f, "%d", &k) == 1);
  for (int i = 0; i < k; i++) {
    Class c; need(fscanf(f, "%lld", &z) == 1); c.penalty = z; c.in.resize((size_t)ranges * cells * cells);
    for (auto &b : c.in) { char ch; need(fscanf(f, " %c", &ch) == 1); b = ch == '1'; }
    K.push_back(c);
  }
  need(fscanf(f, "%d", &n) == 1);
  for (int i = 0; i < n; i++) { Point p; need(fscanf(f, "%d %d %lld", &p.x, &p.y, &z) == 3); p.w = z; P.push_back(p); }
  need(fscanf(f, "%lld", &z) == 1); cap = z;
  need(fscanf(f, "%d %lf %lf", &n, &from, &step) == 3);       // exact ranges cover (0, from]; then steps of relative size `step`
  std::vector<Exact> X(n); for (auto &e : X) { long long p, q; need(fscanf(f, "%lf %lf %lld %lld", &e.lo, &e.hi, &p, &q) == 4); e.p = p; e.q = q; }
  fclose(f);
  for (int i = 0; i < n; i++) need(X[i].lo < X[i].hi && (i ? X[i].lo <= X[i - 1].hi : X[i].lo <= 0));   // no gaps
  need(n ? X[n - 1].hi >= from : from <= 0);

  std::atomic<bool> bad(false); std::atomic<long> sweeps(0); std::mutex m; I worstExact = 0, worstWide = 0; double badAt = 0;
  auto parallel = [&](size_t count, size_t chunk, auto work) {
    std::atomic<size_t> next(0); std::vector<std::thread> t;
    for (int i = 0; i < threads; i++) t.emplace_back([&] { Sweeper S; for (;;) { size_t a = next.fetch_add(chunk); if (a >= count || bad) return; for (size_t j = a; j < std::min(count, a + chunk) && !bad; j++) work(S, j); } });
    for (auto &x : t) x.join();
  };
  // 1. Between neighbouring critical tilts one sample decides. |tilt - tilt'| <= 2 |T - T'| for T = tan(tilt/2).
  parallel(X.size(), 32, [&](Sweeper &S, size_t i) {
    double t = (double)X[i].p / X[i].q, d = 2 * std::max(X[i].hi - t, t - X[i].lo) * (1 + 1e-9) + 1e-14;
    int r = 0; while (r + 1 < ranges && X[i].hi > rangeEnd[r + 1]) r++;
    need(X[i].lo >= rangeEnd[r] || r == 0);                   // the whole range lies in one range of the class tables
    I s = S.heaviest(X[i].p, X[i].q, 0, 3.6 * d, r); sweeps++;
    std::lock_guard<std::mutex> g(m); worstExact = std::max(worstExact, s); if (s > cap) { bad = true; badAt = t; }
  });
  // 2. All other tilts: a unit square turned by at most d lies in a square of side 1 + d.
  struct Span { double a, b; int r; }; std::vector<Span> W;
  for (int r = 0; r < ranges; r++) for (double a = std::max(from, rangeEnd[r]); a < rangeEnd[r + 1];) { double b = std::min(rangeEnd[r + 1], a + std::min(1e-3, step * a)); W.push_back({a, b, r}); a = b; }
  parallel(W.size(), 8, [&](Sweeper &S, size_t i) {
    std::vector<Span> todo{W[i]};
    while (!todo.empty() && !bad) {
      Span w = todo.back(); todo.pop_back(); const I q = 1 << 20; I p = std::llround((w.a + w.b) / 2 * q);
      double t = (double)p / q, d = 2 * std::max(w.b - t, t - w.a) * (1 + 1e-9) + 1e-14;
      I s = S.heaviest(p, q, d, 3.6 * d, w.r); sweeps++;
      if (s <= cap) { std::lock_guard<std::mutex> g(m); worstWide = std::max(worstWide, s); continue; }
      if (w.b - w.a < 3e-7) { std::lock_guard<std::mutex> g(m); bad = true; badAt = t; return; }
      double h = (w.a + w.b) / 2; todo.push_back({h, w.b, w.r}); todo.push_back({w.a, h, w.r});
    }
  });
  printf("%s: heaviest square in %zu exact ranges up to T = %.4g: %.6f cap; heaviest bound accepted elsewhere: %.6f cap; %ld sweeps\n", bad ? "NOT PROVED" : "PROVED",
         X.size(), from, (double)worstExact / cap, (double)worstWide / cap, sweeps.load());
  if (bad) printf("  stopped at tilt %.7f degrees\n", 2 * std::atan(badAt) * 180 / M_PI);
  return bad;
}
#endif
