// C interface used by the Python scripts and tests.
#include "polish.hpp"
template <int M> static double descendT(int kind, int n, double size, double *x, int maxit, double cap) {
  Cover<M> c(n, Container((Kind)kind, size));
  D E = c.minimize(x, maxit, 1e-12);
  if (E > cap) return 0;
  std::vector<D> v(x, x + 3 * n);
  Polisher<M> p(c); D V = p.run(v), s = p.sizeOf(V), f = s / size;
  if (!(s > 0) || V > 0.3 * c.h) return 0;
  for (int i = 0; i < n; i++) { v[3 * i] *= f; v[3 * i + 1] *= f; }
  Cover<M> chk(n, Container((Kind)kind, s * (1 - 1e-8)));
  if (chk.eval(v.data(), nullptr) > 1e-10) return 0;
  std::copy(v.begin(), v.end(), x);
  return s;
}
extern "C" {
// Relax and polish in place. Returns the size covered, or 0 when it leaves a hole.
double cover_descend(int M, int kind, int n, double size, double *x, int maxit, double cap) {
  return M == 4 ? descendT<4>(kind, n, size, x, maxit, cap) : descendT<3>(kind, n, size, x, maxit, cap);
}
double cover_eval(int M, int kind, int n, double size, const double *x, double *g) {
  Container K((Kind)kind, size);
  return M == 4 ? Cover<4>(n, K).eval(x, g) : Cover<3>(n, K).eval(x, g);
}
double cover_raw(int M, int kind, int n, double size, const double *x, double *residual) {
  Container K((Kind)kind, size);
  return M == 4 ? Cover<4>(n, K).evalRaw(x, nullptr, residual) : Cover<3>(n, K).evalRaw(x, nullptr, residual);
}
double cover_minimize(int M, int kind, int n, double size, double *x, int maxit, double tol) {
  Container K((Kind)kind, size);
  return M == 4 ? Cover<4>(n, K).minimize(x, maxit, tol) : Cover<3>(n, K).minimize(x, maxit, tol);
}
}
