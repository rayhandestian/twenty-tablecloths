// cover.js - the mathematics behind the page, in plain JavaScript without dependencies.
//
//   Cover.area(shape, container, size, x, g)  uncovered area and its gradient
//   Cover.Relax                               lets the pieces slide until the gaps stop shrinking
//   Cover.check(certificate)                  exact proof check with big integers
//
// Pieces are stored as one flat array x = [cx, cy, angle, cx, cy, angle, ...].
const Cover = (() => {
  const SHAPE = {
    square: { m: 4, h: 0.5, R: Math.SQRT1_2 },
    triangle: { m: 3, h: Math.sqrt(3) / 6, R: 1 / Math.sqrt(3) },
  };

  // Container as half-planes n.p <= H, side 0 at the bottom.
  function sides(container, size) {
    const m = container === 'square' ? 4 : 3, H = size / (2 * Math.tan(Math.PI / m)), out = [];
    for (let k = 0; k < m; k++) { const a = -Math.PI / 2 + 2 * Math.PI * k / m; out.push({ nx: Math.cos(a), ny: Math.sin(a), o: H }); }
    return out;
  }
  function containerPoints(container, size) {
    const m = container === 'square' ? 4 : 3, R = size / (2 * Math.sin(Math.PI / m)), out = [];
    for (let k = 0; k < m; k++) { const a = -Math.PI / 2 + (2 * k - 1) * Math.PI / m; out.push([R * Math.cos(a), R * Math.sin(a)]); }
    return out;
  }
  function containerArea(container, size) {
    return container === 'circle' ? Math.PI * size * size : container === 'square' ? size * size : Math.sqrt(3) / 4 * size * size;
  }
  function corners(shape, cx, cy, t) {
    const { m, R } = SHAPE[shape], out = [];
    for (let k = 0; k < m; k++) { const a = t + (2 * k + 1) * Math.PI / m; out.push([cx + R * Math.cos(a), cy + R * Math.sin(a)]); }
    return out;
  }

  // ---- uncovered area --------------------------------------------------------------------
  // The boundary of the uncovered region is made of polygon edges that no other polygon hides
  // and of container edges that no polygon covers. Green's theorem turns it into the area.
  // Each crossing point is computed once per pair of lines so that both edges agree on it.
  function area(shape, container, size, x, g) {
    const { m, h, R } = SHAPE[shape], n = x.length / 3, L = [];
    for (let i = 0; i < n; i++) for (let k = 0; k < m; k++) {
      const a = x[3 * i + 2] + 2 * Math.PI * k / m, nx = Math.cos(a), ny = Math.sin(a);
      L.push({ nx, ny, o: nx * x[3 * i] + ny * x[3 * i + 1] + h, cx: x[3 * i], cy: x[3 * i + 1], half: 0.5, id: i * m + k });
    }
    const circle = container === 'circle', W = circle ? [] : sides(container, size);
    const pts = circle ? null : containerPoints(container, size), wallHalf = size / 2;
    W.forEach((w, k) => { w.cx = 0; w.cy = 0; w.half = wallHalf; w.id = 1e6 + k; });
    if (g) g.fill(0);
    let E = 0;
    const cross = (p, q) => { if (p.id > q.id) [p, q] = [q, p]; const d = p.nx * q.ny - p.ny * q.nx; return [(p.o * q.ny - q.o * p.ny) / d, (p.nx * q.o - q.nx * p.o) / d]; };
    const along = (e, p) => (p[1] - e.cy) * e.nx - (p[0] - e.cx) * e.ny;
    // cut the span [lo, hi] of edge e by the half-plane of line q; `keep` decides exact ties
    function cut(e, q, s, wall) {
      const b = q.ny * e.nx - q.nx * e.ny; // N . tangent
      if (Math.abs(b) < 1e-12) {
        const same = e.nx * q.nx + e.ny * q.ny > 0;
        if (wall) return same ? e.o < q.o : e.o >= -q.o;
        if (e.id >= 1e6) return same ? e.o <= q.o : -e.o <= q.o;
        return same ? (e.o < q.o || (e.o === q.o && e.id > q.id)) : e.o + q.o >= 0;
      }
      const p = cross(e, q), t = along(e, p);
      if (b > 0) { if (t < s.hi) { s.hi = t; s.ph = p; } } else if (t > s.lo) { s.lo = t; s.pl = p; }
      return s.lo < s.hi;
    }
    const hidden = [];
    function gaps(e, span, skip, emit) {
      hidden.length = 0;
      for (let j = 0; j < n; j++) if (j !== skip) {
        const dx = x[3 * j] - e.cx, dy = x[3 * j + 1] - e.cy;
        if (skip >= 0 ? dx * dx + dy * dy >= 4 * R * R : Math.abs(e.nx * x[3 * j] + e.ny * x[3 * j + 1] - e.o) >= R) continue;
        const s = { lo: span.lo, hi: span.hi, pl: span.pl, ph: span.ph };
        let ok = true;
        for (let k = 0; k < m && ok; k++) ok = cut(e, L[j * m + k], s, false);
        if (ok) hidden.push(s);
      }
      hidden.sort((a, b) => a.lo - b.lo);
      let at = span.lo, p = span.pl;
      for (const s of hidden) { if (s.lo > at) emit(at, s.lo, p, s.pl); if (s.hi > at) { at = s.hi; p = s.ph; } }
      if (at < span.hi) emit(at, span.hi, p, span.ph);
    }
    for (let i = 0; i < n; i++) for (let k = 0; k < m; k++) {
      const e = L[i * m + k], qx = e.cx + h * e.nx, qy = e.cy + h * e.ny;
      const span = { lo: -0.5, hi: 0.5, pl: [qx + 0.5 * e.ny, qy - 0.5 * e.nx], ph: [qx - 0.5 * e.ny, qy + 0.5 * e.nx] };
      let ok = true;
      if (circle) {
        const d = size * size - e.o * e.o; if (d <= 0) continue;
        const r = Math.sqrt(d), A = [e.nx * e.o + e.ny * r, e.ny * e.o - e.nx * r], B = [e.nx * e.o - e.ny * r, e.ny * e.o + e.nx * r];
        const ta = along(e, A), tb = along(e, B);
        if (ta > span.lo) { span.lo = ta; span.pl = A; } if (tb < span.hi) { span.hi = tb; span.ph = B; }
        ok = span.lo < span.hi;
      } else for (const w of W) if (!(ok = cut(e, w, span, true))) break;
      if (!ok) continue;
      gaps(e, span, i, (a, b, A, B) => {
        E -= 0.5 * (A[0] * B[1] - A[1] * B[0]);
        if (g) { const len = b - a; g[3 * i] -= e.nx * len; g[3 * i + 1] -= e.ny * len; g[3 * i + 2] += 0.5 * (b * b - a * a); }
      });
    }
    if (!circle) W.forEach((w, k) => gaps(w, { lo: -wallHalf, hi: wallHalf, pl: pts[k], ph: pts[(k + 1) % W.length] }, -1, (a, b, A, B) => { E += 0.5 * (A[0] * B[1] - A[1] * B[0]); }));
    else {
      // arcs of the circle that no piece covers
      const T = 2 * Math.PI, cov = [];
      for (let i = 0; i < n; i++) {
        const cuts = []; let none = false;
        for (let k = 0; k < m; k++) {
          const e = L[i * m + k]; if (e.o >= size) continue; if (e.o <= -size) { none = true; break; }
          const phi = Math.atan2(e.ny, e.nx), w = Math.acos(e.o / size); cuts.push([phi - w, phi + w]);
        }
        if (none) continue; if (!cuts.length) return 0;
        cuts.sort((a, b) => a[0] - b[0]);
        let reach = -1e9;
        for (let lap = 0; lap < 2; lap++) for (const [a, b] of cuts) { if (lap && a + T * lap > reach) cov.push([reach, a + T * lap]); reach = Math.max(reach, b + T * lap); }
      }
      for (const c of cov) while (c[0] >= Math.PI) { c[0] -= T; c[1] -= T; }
      if (!cov.length) return E + Math.PI * size * size;
      cov.sort((a, b) => a[0] - b[0]);
      let reach = -1e9;
      for (let lap = 0; lap < 2; lap++) for (const [a, b] of cov) { if (lap && a + T * lap > reach) E += 0.5 * size * size * (a + T * lap - reach); reach = Math.max(reach, b + T * lap); }
    }
    return Math.max(0, E);
  }

  // ---- relaxation ------------------------------------------------------------------------
  // The FIRE scheme used for relaxing molecules: pieces have momentum, and are stopped
  // whenever they start to move uphill.
  class Relax {
    constructor(shape, container, size, x) {
      Object.assign(this, { shape, container, size, x, v: new Float64Array(x.length), g: new Float64Array(x.length), dt: 0.12, al: 0.1, good: 0, calm: 0 });
      this.E = area(shape, container, size, x, this.g); this.last = this.E;
    }
    step(frozen = -1) {
      const { x, v, g } = this, turn = 3.2; let p = 0, vv = 0, gg = 0;
      for (let i = 0; i < x.length; i++) { const w = i % 3 === 2 ? turn : 1, f = -g[i] * w; p += f * v[i] / w; vv += v[i] * v[i] / w; gg += f * f / w; }
      if (p > 0) {
        const r = Math.sqrt(vv / (gg + 1e-300));
        for (let i = 0; i < x.length; i++) { const w = i % 3 === 2 ? turn : 1; v[i] = (1 - this.al) * v[i] - this.al * r * g[i] * w; }
        if (++this.good > 5) { this.dt = Math.min(this.dt * 1.1, 0.7); this.al *= 0.99; }
      } else { v.fill(0); this.dt *= 0.5; this.al = 0.1; this.good = 0; }
      let big = 0;
      for (let i = 0; i < x.length; i++) { const w = i % 3 === 2 ? turn : 1; v[i] -= this.dt * g[i] * w; big = Math.max(big, Math.abs(v[i] * this.dt)); }
      const lim = big > 0.06 ? 0.06 / big : 1;
      for (let i = 0; i < x.length; i++) if (Math.floor(i / 3) !== frozen) x[i] += v[i] * this.dt * lim;
      this.E = area(this.shape, this.container, this.size, x, this.g);
      return this.E;
    }
    // true once the uncovered area has stopped falling
    settled() {
      const done = this.E < 1e-9 || this.last - this.E < 2e-4 * this.E; this.last = this.E;
      this.calm = done ? this.calm + 1 : 0; return this.calm >= 3 || this.E < 1e-9;
    }
  }

  // ---- exact check -----------------------------------------------------------------------
  // Numbers (a + b*sqrt3) / d with big integers and d > 0.
  const N = (a, b = 0n, d = 1n) => ({ a, b, d });
  const frac = s => { const [p, q = '1'] = String(s).split('/'); return N(BigInt(p), 0n, BigInt(q)); };
  const add = (p, q) => N(p.a * q.d + q.a * p.d, p.b * q.d + q.b * p.d, p.d * q.d);
  const sub = (p, q) => N(p.a * q.d - q.a * p.d, p.b * q.d - q.b * p.d, p.d * q.d);
  const mul = (p, q) => p.b === 0n && q.b === 0n ? N(p.a * q.a, 0n, p.d * q.d) : N(p.a * q.a + 3n * p.b * q.b, p.a * q.b + p.b * q.a, p.d * q.d);
  const neg = p => N(-p.a, -p.b, p.d);
  const sgn = p => {
    const { a, b } = p; if (b === 0n) return a > 0n ? 1 : a < 0n ? -1 : 0; if (a === 0n) return b > 0n ? 1 : -1;
    if (a > 0n === b > 0n) return a > 0n ? 1 : -1;
    return (a * a > 3n * b * b) === (a > 0n) ? 1 : -1; // opposite signs: the larger square decides
  };
  const div = (p, q) => {
    const c = q.a * q.a - 3n * q.b * q.b, a = (p.a * q.a - 3n * p.b * q.b) * q.d, b = (p.b * q.a - p.a * q.b) * q.d, d = p.d * c;
    return d > 0n ? N(a, b, d) : N(-a, -b, -d);
  };
  const lt = (p, q) => sgn(sub(p, q)) < 0;
  const gcd = (a, b) => { a = a < 0n ? -a : a; b = b < 0n ? -b : b; while (b) [a, b] = [b, a % b]; return a; };
  const slim = p => { const g = gcd(gcd(p.a, p.b), p.d); return g > 1n ? N(p.a / g, p.b / g, p.d / g) : p; };
  const num = p => { // close floating point value, only used to pick candidates
    const sh = Math.max(0, p.d.toString(2).length - 900), D = Number(p.d >> BigInt(sh));
    return (Number(p.a >> BigInt(sh)) + Number(p.b >> BigInt(sh)) * Math.sqrt(3)) / D;
  };
  const ONE = N(1n), ZERO = N(0n), HALF = N(1n, 0n, 2n);
  const SQ = [[ONE, ZERO], [ZERO, ONE], [N(-1n), ZERO], [ZERO, N(-1n)]];
  const TR = [[ONE, ZERO], [N(-1n, 0n, 2n), N(0n, 1n, 2n)], [N(-1n, 0n, 2n), N(0n, -1n, 2n)]];

  // {t : p + t d strictly inside all half-planes}: [lo, hi] with null for unbounded, or null
  function insideSpan(px, py, dx, dy, lines) {
    let lo = null, hi = null;
    for (const { nx, ny, o } of lines) {
      const slope = add(mul(nx, dx), mul(ny, dy)), room = sub(o, add(mul(nx, px), mul(ny, py))), s = sgn(slope);
      if (s > 0) { const t = div(room, slope); if (hi === null || lt(t, hi)) hi = t; }
      else if (s < 0) { const t = div(room, slope); if (lo === null || lt(lo, t)) lo = t; }
      else if (sgn(room) <= 0) return null;
    }
    return lo !== null && hi !== null && !lt(lo, hi) ? null : [lo, hi];
  }
  const toFrac = v => { // exact fraction of a double
    let e = 0; while (!Number.isInteger(v) && e < 1100) { v *= 2; e++; } return N(BigInt(v), 0n, 1n << BigInt(e));
  };
  function outsideSpans(px, py, dx, dy, container, size, walls) {
    if (container === 'circle') { // |p + t d|^2 - r^2 = t^2 + 2 B t + C because |d| = 1
      const B = add(mul(px, dx), mul(py, dy)), C = sub(add(mul(px, px), mul(py, py)), mul(size, size)), D = sub(mul(B, B), C);
      if (sgn(D) < 0) return [[null, null]];
      const root = Math.sqrt(Math.max(0, num(slim(D)))), b = num(slim(B)), out = [];
      for (const s of [-1, 1]) for (const e of [1e-15, 1e-14, 1e-13, 1e-12, 1e-11, 1e-10]) {
        const t = toFrac(-b + s * (root + e));
        if (sgn(add(t, B)) === s && sgn(add(add(mul(t, t), mul(N(2n), mul(B, t))), C)) > 0) { out.push(s < 0 ? [null, t] : [t, null]); break; }
      }
      return out;
    }
    let lo = null, hi = null;
    for (const { nx, ny, o } of walls) {
      const slope = add(mul(nx, dx), mul(ny, dy)), room = sub(o, add(mul(nx, px), mul(ny, py))), s = sgn(slope);
      if (s > 0) { const t = div(room, slope); if (hi === null || lt(t, hi)) hi = t; }
      else if (s < 0) { const t = div(room, slope); if (lo === null || lt(lo, t)) lo = t; }
      else if (sgn(room) < 0) return [[null, null]];
    }
    if (lo !== null && hi !== null && lt(hi, lo)) return [[null, null]];
    return [[null, lo], [hi, null]].filter(([a, b]) => a !== null || b !== null);
  }
  function fills(spans) { // do the open intervals together contain [0, 1]?
    let at = ZERO;
    for (;;) {
      let best = at;
      for (const [lo, hi] of spans) if ((lo === null || lt(lo, at)) && (hi === null || lt(at, hi))) {
        if (hi === null || lt(ONE, hi)) return true;
        if (lt(best, hi)) best = hi;
      }
      if (best === at) return false;
      at = best;
    }
  }
  // Every point of every piece's edge that lies in the container must be strictly inside
  // another piece. See the page or verify.py for why that proves a covering.
  function check(cert) {
    const size = frac(cert.size), sq = cert.shape === 'square', dirs = sq ? SQ : TR, h = sq ? HALF : N(0n, 1n, 6n);
    const raw = cert.pieces.map(p => p.map(frac)), pieces = raw.map(([x, y, u]) => {
      const P = u.a, Q = u.d, d = P * P + Q * Q, c = N(Q * Q - P * P, 0n, d), s = N(2n * P * Q, 0n, d);
      const lines = dirs.map(([a, b]) => { const nx = slim(sub(mul(c, a), mul(s, b))), ny = slim(add(mul(s, a), mul(c, b))); return { nx, ny, o: slim(add(add(mul(nx, x), mul(ny, y)), h)) }; });
      const edges = lines.map(({ nx, ny }) => { const tx = neg(ny), ty = nx; return { px: slim(sub(add(x, mul(h, nx)), mul(HALF, tx))), py: slim(sub(add(y, mul(h, ny)), mul(HALF, ty))), dx: tx, dy: ty }; });
      return { lines, edges, fx: num(x), fy: num(y) };
    });
    const walls = cert.container === 'square' ? SQ.map(([nx, ny]) => ({ nx, ny, o: mul(size, HALF) }))
      : [[ZERO, N(-1n)], [N(0n, 1n, 2n), HALF], [N(0n, -1n, 2n), HALF]].map(([nx, ny]) => ({ nx, ny, o: mul(size, N(0n, 1n, 6n)) }));
    if (cert.pieces.length !== cert.n || !['square', 'triangle', 'circle'].includes(cert.container)) return false;
    // some piece must have its centre in the container
    const within = ([x, y]) => cert.container === 'circle' ? sgn(sub(add(mul(x, x), mul(y, y)), mul(size, size))) <= 0 : walls.every(w => sgn(sub(add(mul(w.nx, x), mul(w.ny, y)), w.o)) <= 0);
    if (!raw.some(within)) return false;
    return pieces.every((p, i) => p.edges.every(e => {
      const spans = outsideSpans(e.px, e.py, e.dx, e.dy, cert.container, size, walls);
      pieces.forEach((q, j) => {
        if (j === i || (q.fx - p.fx) ** 2 + (q.fy - p.fy) ** 2 > 2.01) return;
        const s = insideSpan(e.px, e.py, e.dx, e.dy, q.lines); if (s) spans.push(s);
      });
      return fills(spans);
    }));
  }
  // certificate -> plain numbers
  const toNumber = s => { const [p, q = '1'] = String(s).split('/'); return Number(p) / Number(q); };
  function unpack(cert) {
    const x = new Float64Array(3 * cert.n);
    cert.pieces.forEach((p, i) => { x[3 * i] = toNumber(p[0]); x[3 * i + 1] = toNumber(p[1]); x[3 * i + 2] = 2 * Math.atan(toNumber(p[2])); });
    return x;
  }
  // plain numbers -> certificate for a slightly smaller container
  function certify(shape, container, size, x, shrink = 1e-7) {
    const Q = 2 ** 46, r = v => `${BigInt(Math.round(v * Q))}/${BigInt(Q)}`, P = 2 * Math.PI / SHAPE[shape].m, pieces = [];
    for (let i = 0; i < x.length; i += 3) { const t = x[i + 2] - P * Math.round(x[i + 2] / P); pieces.push([r(x[i] * (1 - shrink)), r(x[i + 1] * (1 - shrink)), r(Math.tan(t / 2))]); }
    return { shape, container, n: x.length / 3, size: `${BigInt(Math.floor(size * (1 - shrink) * 1e9))}/1000000000`, pieces };
  }
  return { SHAPE, area, containerArea, containerPoints, corners, Relax, check, unpack, certify, toNumber };
})();
if (typeof module !== 'undefined') module.exports = Cover;
