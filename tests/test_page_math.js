// The page's own area code and exact checker must agree with the C++ and Python ones.
const fs = require('fs'), path = require('path'), { execFileSync } = require('child_process');
const C = require('../docs/cover.js'), root = path.join(__dirname, '..');
let bad = 0; const say = (ok, m) => { if (!ok) { bad++; console.log('WRONG:', m); } };
let seed = 7; const rnd = () => (seed = (seed * 16807) % 2147483647) / 2147483647;
// gradient against differences, area against sampling
for (const [shape, cont, n, size] of [['square', 'square', 7, 2.2], ['square', 'triangle', 9, 3.7], ['square', 'circle', 10, 1.55], ['triangle', 'square', 12, 2.1], ['triangle', 'triangle', 14, 3.7], ['triangle', 'circle', 13, 1.25]]) {
  let worstG = 0, worstA = 0;
  for (let rep = 0; rep < 6; rep++) {
    const x = Float64Array.from({ length: 3 * n }, (_, i) => i % 3 === 2 ? 6 * rnd() : size * (rnd() - 0.5) * (cont === 'circle' ? 1.6 : 0.9)), g = new Float64Array(3 * n);
    const E = C.area(shape, cont, size, x, g);
    for (let k = 0; k < 3 * n; k++) { const s = x[k]; x[k] = s + 1e-6; const a = C.area(shape, cont, size, x); x[k] = s - 1e-6; const b = C.area(shape, cont, size, x); x[k] = s; worstG = Math.max(worstG, Math.abs((a - b) / 2e-6 - g[k])); }
    const poly = [...Array(n)].map((_, i) => C.corners(shape, x[3 * i], x[3 * i + 1], x[3 * i + 2])), K = cont === 'circle' ? null : C.containerPoints(cont, size);
    const inP = (P, u, v) => P.every((p, i) => { const q = P[(i + 1) % P.length]; return (q[0] - p[0]) * (v - p[1]) - (q[1] - p[1]) * (u - p[0]) >= 0; });
    let hit = 0; const S = 60000;
    for (let s = 0; s < S; s++) { const u = 2 * size * (rnd() - 0.5) , v = 2 * size * (rnd() - 0.5); if ((K ? inP(K, u, v) : u * u + v * v <= size * size) && !poly.some(P => inP(P, u, v))) hit++; }
    const box = 4 * size * size, p = hit / S; worstA = Math.max(worstA, Math.abs(p * box - E) / (box * Math.sqrt(p * (1 - p) / S) + 1e-9));
  }
  say(worstG < 1e-4 && worstA < 5, `${shape} ${cont} gradient ${worstG} area ${worstA} sigma`);
}
// exact checker
const dir = process.argv[2] || path.join(root, 'certificates'); let t = 0, k = 0, damaged = 0;
for (const f of fs.readdirSync(dir).filter(f => f.endsWith('.json'))) {
  const c = JSON.parse(fs.readFileSync(path.join(dir, f))), t0 = performance.now(); say(C.check(c), f + ' rejected'); t += performance.now() - t0; k++;
  const [p, q] = c.size.split('/').map(BigInt); say(!C.check({ ...c, size: `${p * 10000001n}/${(q || 1n) * 10000000n}` }), f + ' accepted at a larger size'); damaged++;
  const x = C.unpack(c), size = C.toNumber(c.size); say(C.area(c.shape, c.container, size, x) < 1e-12, f + ' has uncovered area');
  for (let r = 0; r < 3; r++) { const i = Math.floor(rnd() * c.n), y = Float64Array.from([...x].filter((_, j) => Math.floor(j / 3) !== i)); if (C.area(c.shape, c.container, size, y) > 1e-6) { say(!C.check({ ...c, n: c.n - 1, pieces: c.pieces.filter((_, j) => j !== i) }), f + ' accepted without piece ' + i); damaged++; } }
}
console.log(`${k} certificates checked in the page's code, ${(t / k).toFixed(0)} ms each; ${damaged} damaged copies; ${bad} wrong answers`);
process.exit(bad ? 1 : 0);
