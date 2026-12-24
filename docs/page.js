// page.js - drawing and interaction. The mathematics is in cover.js, the coverings in data.js.
{
  const $ = id => document.getElementById(id), css = n => getComputedStyle(document.documentElement).getPropertyValue(n).trim();
  const INK = css('--ink'), calm = matchMedia('(prefers-reduced-motion:reduce)');
  // cloth colours: straight cloths are blue, then one colour per direction of tilt
  const DYE = ['#2256a8', '#d6322b', '#d98a00', '#6d3b8e', '#157a5a', '#b0417f', '#4d5b6e', '#8a5a2b'];

  // ---- gingham -----------------------------------------------------------------------------
  const cache = new Map();
  function cloth(shape, dye, px) { // one woven cloth, white and dyed, on a transparent canvas
    const key = shape + dye + px; if (cache.has(key)) return cache.get(key);
    const c = document.createElement('canvas'), { m, R } = Cover.SHAPE[shape], r = R * px; c.width = c.height = Math.ceil(2 * r) + 2;
    const g = c.getContext('2d'), mid = c.width / 2, path = f => { g.beginPath(); for (let k = 0; k < m; k++) { const a = (2 * k + 1) * Math.PI / m; g.lineTo(mid + f * r * Math.cos(a), mid + f * r * Math.sin(a)); } g.closePath(); };
    g.save(); path(1); g.clip(); g.fillStyle = '#fff'; g.fillRect(0, 0, c.width, c.height);
    g.fillStyle = dye;
    if (px >= 24) {
      const w = px / 9; g.globalAlpha = 0.34;
      for (let q = -7; q <= 7; q += 2) { const at = mid + q * w - w / 2; g.fillRect(at, 0, w, c.height); g.fillRect(0, at, c.width, w); }
    } else { g.globalAlpha = 0.34; g.fillRect(0, 0, c.width, c.height); }
    g.restore();
    g.strokeStyle = dye; g.globalAlpha = 0.9; g.lineWidth = Math.max(1, px / 70); path(1 - 0.5 * g.lineWidth / r); g.stroke();
    if (px >= 70) { g.globalAlpha = 0.35; g.lineWidth = 1; g.setLineDash([px / 26, px / 40]); path(0.93); g.stroke(); }
    cache.set(key, c); return c;
  }
  function dyes(shape, x) { // group cloths by tilt
    const P = 2 * Math.PI / Cover.SHAPE[shape].m, half = shape === 'square' ? P : P / 2, n = x.length / 3, seen = [], out = new Array(n);
    const ref = shape === 'square' ? 0 : Math.PI / 6; // directions parallel to the bottom of the table
    const tilt = i => { let a = (x[3 * i + 2] - ref) % half; if (a < 0) a += half; return a; };
    for (let i = 0; i < n; i++) { const a = tilt(i); let s = seen.find(s => { const d = Math.abs(s.a - a); return Math.min(d, half - d) < 0.02; }); if (!s) seen.push(s = { a, k: 0 }); s.k++; out[i] = s; }
    const straight = seen.find(s => Math.min(s.a, half - s.a) < 0.02), rest = seen.filter(s => s !== straight).sort((p, q) => q.k - p.k);
    if (straight) straight.c = 0; rest.forEach((s, i) => { s.c = 1 + i % (DYE.length - 1); });
    return out.map(s => s.c);
  }
  // ---- one picture -------------------------------------------------------------------------
  function view(cv, container, size, over = 0.42) {
    const w = cv.clientWidth, h = cv.clientHeight || w, dpr = Math.min(2, devicePixelRatio || 1);
    if (cv.width !== Math.round(w * dpr) || cv.height !== Math.round(h * dpr)) { cv.width = Math.round(w * dpr); cv.height = Math.round(h * dpr); }
    let r = size / 2, cy = 0;
    if (container === 'circle') r = size; if (container === 'triangle') { r = size / 2; cy = size * Math.sqrt(3) / 12; }
    const px = Math.min(cv.width, cv.height) / (2 * (r + over));
    return { px, X: x => cv.width / 2 + x * px, Y: y => cv.height / 2 - (y - cy) * px, back: (u, v) => [(u * dpr - cv.width / 2) / px, cy - (v * dpr - cv.height / 2) / px] };
  }
  function tablePath(g, V, container, size) {
    if (container === 'circle') { g.moveTo(V.X(size), V.Y(0)); g.arc(V.X(0), V.Y(0), size * V.px, 0, 7); g.closePath(); return; }
    Cover.containerPoints(container, size).forEach(([x, y], i) => i ? g.lineTo(V.X(x), V.Y(y)) : g.moveTo(V.X(x), V.Y(y))); g.closePath();
  }
  function draw(cv, shape, container, size, x, dye, o = {}) {
    const g = cv.getContext('2d'), V = view(cv, container, size, o.over), n = x.length / 3, bucket = Math.max(6, Math.round(V.px));
    g.setTransform(1, 0, 0, 1, 0, 0); g.clearRect(0, 0, cv.width, cv.height);
    const piece = i => { Cover.corners(shape, x[3 * i], x[3 * i + 1], x[3 * i + 2]).forEach(([a, b], k) => k ? g.lineTo(V.X(a), V.Y(b)) : g.moveTo(V.X(a), V.Y(b))); g.closePath(); };
    const lay = i => { const c = cloth(shape, DYE[dye[i]], bucket), s = V.px / bucket; g.save(); g.translate(V.X(x[3 * i]), V.Y(x[3 * i + 1])); g.rotate(-x[3 * i + 2]); g.scale(s, s); g.drawImage(c, -c.width / 2, -c.height / 2); g.restore(); };
    // the part that hangs over the edge
    g.save(); g.beginPath(); g.rect(0, 0, cv.width, cv.height); tablePath(g, V, container, size); g.clip('evenodd');
    g.globalAlpha = 0.5; for (let i = 0; i < n; i++) lay(i); g.restore();
    // the table: bare wood first, then white linen where any cloth lies, then the weaves on top of each other
    g.fillStyle = INK; g.beginPath(); tablePath(g, V, container, size); g.fill();
    g.save(); g.beginPath(); tablePath(g, V, container, size); g.clip();
    g.fillStyle = '#fff'; if (o.sheet) { const [u, v, w] = o.sheet; g.fillRect(V.X(u), V.Y(v + w), w * V.px, w * V.px); }
    for (let i = 0; i < n; i++) { g.beginPath(); piece(i); g.fill(); }
    g.globalCompositeOperation = 'multiply'; for (let i = 0; i < n; i++) lay(i); g.restore();
    g.strokeStyle = o.edge || INK; g.lineWidth = Math.max(1.5, V.px / 42); g.lineJoin = 'miter'; g.beginPath(); tablePath(g, V, container, size); g.stroke();
    if (o.held >= 0) { g.strokeStyle = INK; g.lineWidth = Math.max(2, V.px / 30); g.beginPath(); piece(o.held); g.stroke(); }
    return V;
  }

  // ---- the table at the top ------------------------------------------------------------------
  const items = COVERINGS.map(c => ({ ...c, x: Cover.unpack(c), s: Cover.toNumber(c.size) }));
  items.forEach(c => { // room for the cloths that hang over the edge
    const pts = [...Array(c.n)].flatMap((_, i) => Cover.corners(c.shape, c.x[3 * i], c.x[3 * i + 1], c.x[3 * i + 2])), box = c.container === 'circle' ? c.s : c.s / 2, cy = c.container === 'triangle' ? c.s * Math.sqrt(3) / 12 : 0;
    c.over = Math.max(0.3, ...pts.map(([a, b]) => Math.max(Math.abs(a), Math.abs(b - cy)) - box)) + 0.04;
  });
  const table = $('table'), state = $('state'), which = $('which');
  const TABLE = { square: 'square', triangle: 'three-sided', circle: 'round' };
  const side = c => c.container === 'circle' ? 'radius' : 'side';
  const cloths = c => `${c.n} ${c.shape === 'square' ? '' : 'triangular '}cloths`;
  const cutTo = (v, d) => (Math.floor(v * 10 ** d + 1e-7) / 10 ** d).toFixed(d); // sizes are cut off, never rounded up
  const show = v => cutTo(v, 4);
  let it, x, dye, job = null, held = -1, frame = 0;
  const redraw = () => { draw(table, it.shape, it.container, it.s, x, dye, { held, over: it.over }); };
  const bare = () => Cover.area(it.shape, it.container, it.s * (1 - 2e-9), x) / Cover.containerArea(it.container, it.s);
  const say = t => { if (state.textContent !== t) state.textContent = t; };
  const percent = b => b * 100 < 0.1 ? 'less than 0.1%' : (b * 100).toFixed(1) + '%';
  function report(b) {
    if (b < 1e-9) say(`Covered. ${cloths(it)[0].toUpperCase() + cloths(it).slice(1)} on a ${TABLE[it.container]} table with ${side(it)} ${show(it.s)}, and no bare spot.`);
    else say(`${percent(b)[0].toUpperCase() + percent(b).slice(1)} of the table is bare. ${job && job.kind === 'relax' ? 'Settling.' : 'Shake again, move a cloth by hand, or show the answer.'}`);
  }
  function stop() { cancelAnimationFrame(frame); job = null; }
  function run(j) { stop(); job = j; const loop = now => { if (job !== j) return; if (j.tick(now)) frame = requestAnimationFrame(loop); else { job = null; redraw(); j.end && j.end(); } }; if (calm.matches) { while (j.tick(Infinity)); job = null; redraw(); j.end && j.end(); } else frame = requestAnimationFrame(loop); }
  const ease = t => t < 0.5 ? 4 * t ** 3 : 1 - (-2 * t + 2) ** 3 / 2;
  function glide(to, ms, end) { // move every cloth to its place in `to`
    const from = Float64Array.from(x), P = 2 * Math.PI / Cover.SHAPE[it.shape].m, d = to.map((v, i) => { let e = v - from[i]; if (i % 3 === 2) e -= P * Math.round(e / P); return e; }); let t0 = 0;
    run({ kind: 'glide', tick(now) { t0 = t0 || now; const t = now === Infinity ? 1 : Math.min(1, (now - t0) / ms), f = ease(t); for (let i = 0; i < x.length; i++) x[i] = from[i] + d[i] * f; if (t < 1) redraw(); return t < 1; }, end });
  }
  function relax() {
    const r = new Cover.Relax(it.shape, it.container, it.s, x); let k = 0;
    const j = { kind: 'relax', tick() { for (let q = 0; q < 4; q++) r.step(); if (++k % 12 === 0) { dye = dyes(it.shape, x); report(r.E / Cover.containerArea(it.container, it.s)); if (r.settled() || k > 1500) return false; } redraw(); return true; }, end() { dye = dyes(it.shape, x); redraw(); report(bare()); } };
    run(j);
  }
  function shake() {
    const n = it.n, to = new Float64Array(3 * n), pts = it.container === 'circle' ? null : Cover.containerPoints(it.container, it.s);
    for (let i = 0; i < n; i++) {
      let a, b; const r = it.container === 'circle' ? it.s : it.s * 0.6;
      do { a = r * (2 * Math.random() - 1); b = r * (2 * Math.random() - 1); } while (pts ? !pts.every((p, k) => { const q = pts[(k + 1) % pts.length]; return (q[0] - p[0]) * (b - p[1]) - (q[1] - p[1]) * (a - p[0]) >= 0; }) : a * a + b * b > r * r);
      to[3 * i] = a * 0.96; to[3 * i + 1] = b * 0.96; to[3 * i + 2] = 7 * Math.random();
    }
    say('Shaking the cloths.'); glide(to, 650, () => { dye = dyes(it.shape, x); redraw(); relax(); });
  }
  function pair(a, b) { // send each cloth to a nearby place, with improving swaps
    const n = a.length / 3, to = [...Array(n).keys()], d = (i, j) => (a[3 * i] - b[3 * j]) ** 2 + (a[3 * i + 1] - b[3 * j + 1]) ** 2;
    for (let pass = 0, moved = true; moved && pass < 60; pass++) { moved = false; for (let i = 0; i < n; i++) for (let j = 0; j < i; j++) if (d(i, to[j]) + d(j, to[i]) < d(i, to[i]) + d(j, to[j]) - 1e-12) { [to[i], to[j]] = [to[j], to[i]]; moved = true; } }
    const out = new Float64Array(3 * n); to.forEach((j, i) => { for (let c = 0; c < 3; c++) out[3 * i + c] = b[3 * j + c]; }); return out;
  }
  function answer() { const to = pair(x, it.x); glide(to, 900, () => { x = to; dye = dyes(it.shape, x); held = -1; redraw(); report(bare()); }); }
  function choose(i, top) {
    stop(); it = items[i]; x = Float64Array.from(it.x); dye = dyes(it.shape, x); held = -1; which.value = i;
    table.setAttribute('aria-label', `${cloths(it)} covering a ${TABLE[it.container]} table with ${side(it)} ${show(it.s)}`);
    redraw(); report(bare()); if (top) { $('top').scrollIntoView({ behavior: calm.matches ? 'auto' : 'smooth' }); table.focus({ preventScroll: true }); }
  }
  which.innerHTML = items.map((c, i) => `<option value="${i}">${cloths(c)} on a ${TABLE[c.container]} table, ${side(c)} ${show(c.s)}</option>`).join('');
  which.onchange = () => choose(+which.value);
  $('shake').onclick = shake; $('settle').onclick = relax; $('answer').onclick = answer;
  // dragging
  {
    let mode = '', last = null;
    const at = e => { const r = table.getBoundingClientRect(); return view(table, it.container, it.s, it.over).back(e.clientX - r.left, e.clientY - r.top); };
    const inside = (i, [a, b]) => { const P = Cover.corners(it.shape, x[3 * i], x[3 * i + 1], x[3 * i + 2]); return P.every((p, k) => { const q = P[(k + 1) % P.length]; return (q[0] - p[0]) * (b - p[1]) - (q[1] - p[1]) * (a - p[0]) >= 0; }); };
    table.onpointerdown = e => {
      const p = at(e); let best = -1, near = 9;
      for (let i = 0; i < it.n; i++) if (inside(i, p)) { const d = Math.hypot(p[0] - x[3 * i], p[1] - x[3 * i + 1]); if (d < near) { near = d; best = i; } }
      if (best < 0) return;
      stop(); e.preventDefault(); table.setPointerCapture(e.pointerId); table.classList.add('held'); held = best; last = p; mode = near > Cover.SHAPE[it.shape].R * 0.72 ? 'turn' : 'move'; redraw();
    };
    table.onpointermove = e => {
      if (!mode) return; const p = at(e), i = 3 * held;
      if (mode === 'move') { x[i] += p[0] - last[0]; x[i + 1] += p[1] - last[1]; }
      else x[i + 2] += Math.atan2(p[1] - x[i + 1], p[0] - x[i]) - Math.atan2(last[1] - x[i + 1], last[0] - x[i]);
      last = p; dye = dyes(it.shape, x); redraw(); report(bare());
    };
    table.onpointerup = table.onpointercancel = () => { mode = ''; table.classList.remove('held'); held = -1; redraw(); };
    table.onkeydown = e => {
      const move = { ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, 1], ArrowDown: [0, -1] }[e.key];
      if (e.key.toLowerCase() === 'n') held = (held + 1) % it.n;
      else if (move && held >= 0) { x[3 * held] += 0.03 * move[0]; x[3 * held + 1] += 0.03 * move[1]; }
      else if ((e.key === ',' || e.key === '.') && held >= 0) x[3 * held + 2] += e.key === ',' ? 0.05 : -0.05;
      else return;
      stop(); e.preventDefault(); dye = dyes(it.shape, x); redraw(); report(bare());
    };
    table.onblur = () => { held = -1; redraw(); };
  }

  // ---- every size ----------------------------------------------------------------------------
  const base = Object.fromEntries([[3, 12], [4, 20], [5, 30]].map(([k, n]) => [k, items.find(c => c.shape === 'square' && c.container === 'square' && c.n === n)]));
  function combine(k) { // blocks of 3, 4 or 5 along the diagonal, straight cloths elsewhere
    const js = [...Array(Math.floor(k / 3) - 1).fill(3), 3 + k % 3], e = Math.min(...js.map(j => base[j].s - j)), out = [], at = []; let p = 0;
    for (const j of js) { const c = base[j], mid = p + (j + e) / 2; for (let i = 0; i < c.n; i++) out.push(c.x[3 * i] + mid, c.x[3 * i + 1] + mid, c.x[3 * i + 2]); at.push([p, j]); p += j; }
    const inBlocks = out.length / 3;
    at.forEach(([p2, b], q) => at.slice(0, q).forEach(([p1, a]) => { for (let i = 0; i < a; i++) for (let m = 0; m < b; m++) { const u = p1 + i + 0.5, v = p2 + e + m + 0.5; out.push(u, v, 0, v, u, 0); } }));
    const c = (k + e) / 2; return { js, inBlocks, side: k + e, x: Float64Array.from(out, (v, i) => i % 3 === 2 ? v : v - c) };
  }
  const slider = $('k');
  function sizes() {
    const k = +slider.value, c = combine(k), n = c.x.length / 3;
    const cv = $('sizes'), V = draw(cv, 'square', 'square', c.side, c.x, dyes('square', c.x), { edge: '#fff', over: 0.46 }), g = cv.getContext('2d'); let p = -c.side / 2;
    g.strokeStyle = INK; g.lineWidth = Math.max(2, V.px / 26); for (const j of c.js) { const w = j + c.side - k; g.strokeRect(V.X(p), V.Y(p + w), w * V.px, w * V.px); p += j; }
    $('sizes').setAttribute('aria-label', `${n} cloths covering a table just over ${k} by ${k}`);
    const parts = c.js.map(j => base[j].n).join(' + ');
    $('ktext').textContent = `${n} cloths cover a table just over ${k} × ${k}. ` + (c.js.length > 1 ? `The diagonal blocks take ${parts}, and ${n - c.inBlocks} more lie straight.` : 'This is one of the three building blocks.') + ` Laid straight, it would take ${(k + 1) ** 2}.`;
  }
  slider.oninput = sizes;

  // from one size to the next: a row, a column and two cloths in the corner. a says how far the
  // old covering reaches past k; the real one (0.0159 for k = 3) would be too small to see.
  function corner(cv, k = 3, a = 0.45) {
    const t = Math.atan(a), c = Math.cos(t), s = Math.sin(t), e = (1 - c) / (c + s), T = k + 1 + e, o = -T / 2, x = [];
    for (let i = 0; i < k; i++) x.push(o + i + 0.5, o + k + e + 0.5, 0, o + k + e + 0.5, o + i + 0.5, 0);
    x.push(o + k + 0.5, o + k + e + 0.5, 0);
    const w = ((1 + e) * s - (1 + e - a) * c) / 2, h = ((1 + e) * c + e * s) / 2;
    x.push(o + T + w * c - h * s, o + k + w * s + h * c, t);
    const V = draw(cv, 'square', 'square', T, Float64Array.from(x), dyes('square', x), { edge: '#fff', over: 0.42, sheet: [o, o, k + a] }), g = cv.getContext('2d');
    g.strokeStyle = INK; g.lineWidth = Math.max(1.5, V.px / 40); g.strokeRect(V.X(o), V.Y(o + k + a), (k + a) * V.px, (k + a) * V.px);
    g.fillStyle = INK; g.textAlign = 'center'; g.font = `${V.px * 0.36}px ${css('--sign')}`; g.fillText('the old covering', V.X(o + k / 2), V.Y(o + k / 2) + V.px * 0.12);
  }

  // ---- crumbs: why fewer cannot do it ----------------------------------------------------------
  // CRUMBS holds weighted points on a 3 x 3 table. No open unit square catches more than CRUMBS.cap.
  const pan = $('crumbs'), weigh = $('weigh'), C3 = CRUMBS.points.map(([a, b, w]) => ({ x: a / CRUMBS.grid - CRUMBS.side / 2, y: b / CRUMBS.grid - CRUMBS.side / 2, w }));
  const heavy = C3.reduce((s, c) => s + c.w, 0), fmt = v => v.toLocaleString('en-US');
  let one = [0.62, 0.31, 0.4], climb = 0, record = 0;
  const under = ([a, b, t], { x, y }) => { const c = Math.cos(t), s = Math.sin(t), u = c * (x - a) + s * (y - b), v = c * (y - b) - s * (x - a); return Math.abs(u) < 0.5 && Math.abs(v) < 0.5; }; // strictly inside
  const caught = p => C3.reduce((s, c) => under(p, c) ? s + c.w : s, 0);
  function crumbs() {
    const V = view(pan, 'square', CRUMBS.side, 0.5), g = pan.getContext('2d'), n = caught(one), b = Math.max(6, Math.round(V.px)), weave = cloth('square', DYE[0], b);
    const lay = () => { g.save(); g.translate(V.X(one[0]), V.Y(one[1])); g.rotate(-one[2]); g.scale(V.px / b, V.px / b); g.drawImage(weave, -weave.width / 2, -weave.height / 2); g.restore(); };
    g.setTransform(1, 0, 0, 1, 0, 0); g.clearRect(0, 0, pan.width, pan.height);
    g.save(); g.beginPath(); g.rect(0, 0, pan.width, pan.height); tablePath(g, V, 'square', CRUMBS.side); g.clip('evenodd'); g.globalAlpha = 0.6; lay(); g.restore();
    g.fillStyle = INK; g.beginPath(); tablePath(g, V, 'square', CRUMBS.side); g.fill();
    g.save(); g.beginPath(); tablePath(g, V, 'square', CRUMBS.side); g.clip(); lay(); g.restore();
    for (const c of C3) { const r = V.px * 0.0009 * Math.sqrt(c.w) + 0.6, u = under(one, c); g.fillStyle = u ? css('--red') : css('--field'); g.beginPath(); g.arc(V.X(c.x), V.Y(c.y), r, 0, 7); g.fill(); }
    record = Math.max(record, n);
    weigh.textContent = `This cloth catches ${fmt(n)}. Your best so far is ${fmt(record)}, and the limit is ${fmt(CRUMBS.cap)}.`;
  }
  function start() { cancelAnimationFrame(climb); climb = 0; one = [2.2 * Math.random() - 1.1, 2.2 * Math.random() - 1.1, 1.57 * Math.random()]; crumbs(); }
  function ascend() { // random small moves, kept when they catch at least as much
    cancelAnimationFrame(climb); let h = 0.25, n = caught(one), idle = 0;
    const tick = () => {
      for (let k = 0; k < 40; k++) { const p = one.map(v => v + h * (Math.random() + Math.random() - 1)), m = caught(p); if (m >= n) { if (m > n) idle = 0; n = m; one = p; } if (++idle > 160) { h *= 0.6; idle = 0; } }
      if (h > 4e-4) { if (calm.matches) return tick(); crumbs(); climb = requestAnimationFrame(tick); } else { climb = 0; crumbs(); }
    }; tick();
  }
  $('climb').onclick = ascend; $('elsewhere').onclick = start;
  {
    let mode = '', last = null; const at = e => { const r = pan.getBoundingClientRect(); return view(pan, 'square', CRUMBS.side, 0.5).back(e.clientX - r.left, e.clientY - r.top); };
    pan.onpointerdown = e => {
      const p = at(e), d = Math.hypot(p[0] - one[0], p[1] - one[1]); if (d > 0.75) return;
      cancelAnimationFrame(climb); e.preventDefault(); pan.setPointerCapture(e.pointerId); pan.classList.add('held'); last = p; mode = d > 0.5 ? 'turn' : 'move';
    };
    pan.onpointermove = e => {
      if (!mode) return; const p = at(e);
      if (mode === 'move') { one[0] += p[0] - last[0]; one[1] += p[1] - last[1]; } else one[2] += Math.atan2(p[1] - one[1], p[0] - one[0]) - Math.atan2(last[1] - one[1], last[0] - one[0]);
      last = p; crumbs();
    };
    pan.onpointerup = pan.onpointercancel = () => { mode = ''; pan.classList.remove('held'); };
    pan.onkeydown = e => {
      const move = { ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, 1], ArrowDown: [0, -1] }[e.key], h = e.shiftKey ? 0.004 : 0.03;
      if (move) { one[0] += h * move[0]; one[1] += h * move[1]; } else if (',.<>'.includes(e.key)) one[2] += (',<'.includes(e.key) ? 1.5 : -1.5) * h; else return;
      cancelAnimationFrame(climb); e.preventDefault(); crumbs();
    };
  }

  // ---- records -------------------------------------------------------------------------------
  const news = items.map((c, i) => ({ c, i })).filter(({ c }) => c.old);
  $('grid').innerHTML = news.map(({ c, i }) => `<button type="button" data-i="${i}"><canvas></canvas><b>${cloths(c)}, ${TABLE[c.container]} table</b><span>${side(c)[0].toUpperCase() + side(c).slice(1)} ${cutTo(c.s, 5)}, up from ${c.old.value}</span><span>${c.note ? c.note : c.old.by === 'trivial' ? 'Nothing better than a plain grid was listed' : `Before: ${c.old.by}, ${c.old.date}`}</span></button>`).join('');
  $('grid').onclick = e => { const b = e.target.closest('button'); if (b) choose(+b.dataset.i, true); };
  const thumbs = () => $('grid').querySelectorAll('button').forEach(b => { const c = items[+b.dataset.i]; draw(b.firstElementChild, c.shape, c.container, c.s, c.x, dyes(c.shape, c.x), { over: c.over }); });

  // ---- proofs --------------------------------------------------------------------------------
  const line = (c, t) => `<li><b>${cloths(c)}</b><br>${side(c)} ${c.s.toFixed(9)}${t}</li>`;
  $('proofs').innerHTML = items.map(c => line(c, '')).join('');
  $('prove').onclick = async e => {
    e.target.disabled = true; let good = 0; const li = $('proofs').children;
    for (let i = 0; i < items.length; i++) { $('verdict').textContent = `Checking ${i + 1} of ${items.length}.`; await new Promise(r => setTimeout(r)); const ok = Cover.check(COVERINGS[i]); good += ok; li[i].outerHTML = line(items[i], ok ? ', proved' : ', FAILED'); }
    $('verdict').textContent = good === items.length ? `All ${good} coverings are proved, using exact fractions only.` : `${items.length - good} of ${items.length} coverings failed the check.`; e.target.disabled = false;
  };

  choose(Math.max(0, items.findIndex(c => c.shape === 'square' && c.container === 'square' && c.n === 20))); sizes(); thumbs(); crumbs(); corner($('corner')); document.fonts.ready.then(() => corner($('corner')));
  window.Cloths = { draw, dyes, items, corner }; // used by tools/make_hero.py
  const ro = new ResizeObserver(() => { redraw(); sizes(); thumbs(); crumbs(); corner($('corner')); }); ro.observe(document.body);
}
