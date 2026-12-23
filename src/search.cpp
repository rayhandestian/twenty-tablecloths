// search.cpp - look for coverings of a large container by n unit polygons.
//
//   search <shape 3|4> <container 3|4|0|2> <n> <known size> <seconds> <seed> <outfile> [report above] [symmetry] [start file]
//
// AVOID=<size> in the environment forbids one size, to look past a known trivial covering.
// MAXALIGNED=<count> caps the number of polygons parallel to the container.
// RECT=<a>x<b> sets the proportions of container 2, a rectangle; its size is a scale factor.
// OPENSIDES=1 rejects coverings of a square in which some line across is covered by k straight squares.
// symmetry: none, c<k> (rotation by 360/k degrees), d<angle> (mirror line at that many degrees)
#include "ils.hpp"

int main(int argc, char **argv) {
  if (argc < 8) { std::fprintf(stderr, "usage: search shape container n known seconds seed outfile [report above] [symmetry] [start file]\n"); return 1; }
  int M = atoi(argv[1]); Kind k = (Kind)atoi(argv[2]); int n = atoi(argv[3]);
  D t = atof(argv[4]); double sec = atof(argv[5]); uint64_t seed = strtoull(argv[6], 0, 10);
  double mr = argc > 8 ? atof(argv[8]) : 0;
  std::vector<std::vector<D>> pool;
  std::string sym = argc > 9 ? argv[9] : "none";
  if (argc > 10) {
    std::ifstream f(argv[10]); std::string line;
    while (std::getline(f, line)) {
      std::istringstream is(line); int m, kk, nn; D s; is >> m >> kk >> nn >> s;
      if (m != M || kk != (int)k || nn != n) continue;
      std::vector<D> x(3 * n); for (auto &v : x) is >> v;
      for (int i = 0; i < n; i++) { x[3 * i] /= s; x[3 * i + 1] /= s; }
      pool.push_back(x);
    }
  }
  double avoid = getenv("AVOID") ? atof(getenv("AVOID")) : 0;
  double avoidTol = getenv("AVOIDTOL") ? atof(getenv("AVOIDTOL")) : 2e-6;
  if (getenv("RECT")) sscanf(getenv("RECT"), "%lfx%lf", &rectA, &rectB);
  auto go = [&](auto &s) { s.avoid = avoid; s.avoidTol = avoidTol; if (getenv("MAXALIGNED")) s.maxAligned = atoi(getenv("MAXALIGNED")); s.openSides = getenv("OPENSIDES") != nullptr; s.pool = pool; s.symName = sym; s.run(sec); };
  if (M == 4) { Search<4> s(n, k, t, seed, argv[7], mr); go(s); }
  else { Search<3> s(n, k, t, seed, argv[7], mr); go(s); }
}
