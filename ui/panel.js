/* BADUMTSSS: the whole panel is one pen drawing, 1100 x 760. White line on black, nothing else. */
{
const W = 1100, H = 760, BG = '#060606', INK = '#f6f5f1', DIM = '#a3a19b';
const cv = document.getElementById('c'), g = cv.getContext('2d');
const calm = matchMedia('(prefers-reduced-motion:reduce)').matches;
let F = 0, now = 0, boil = 1, warp = null;                                  /* F: which of the 4 drawings of a line is shown */

/* ------------------------------------------------------------------ the pen */
const hash = n => { const s = Math.sin(n * 127.1) * 43758.5453; return s - Math.floor(s); };
const noise = (x, s) => { const i = Math.floor(x), f = x - i, u = f * f * (3 - 2 * f); return (hash(i + s * 57.3) * (1 - u) + hash(i + 1 + s * 57.3) * u) * 2 - 1; };
function sample(p, curve, closed) {
  const n = p.length / 2, out = [], at = i => { const k = closed ? (i + n) % n : Math.max(0, Math.min(n - 1, i)); return [p[2 * k], p[2 * k + 1]]; };
  for (let i = 0; i < (closed ? n : n - 1); i++) {
    const a = at(i - 1), b = at(i), c = at(i + 1), d = at(i + 2), m = Math.max(1, Math.ceil(Math.hypot(c[0] - b[0], c[1] - b[1]) / 9));
    for (let j = 0; j < m; j++) { const t = j / m;
      if (!curve) out.push([b[0] + (c[0] - b[0]) * t, b[1] + (c[1] - b[1]) * t]);
      else { const q = k => .5 * (2 * b[k] + (c[k] - a[k]) * t + (2 * a[k] - 5 * b[k] + 4 * c[k] - d[k]) * t * t + (3 * b[k] - a[k] - 3 * c[k] + d[k]) * t * t * t); out.push([q(0), q(1)]); } }
  }
  out.push(at(closed ? 0 : n - 1)); return out;
}
/* o: curve, closed, w width, col, fill, s seed, a wobble, over (hand overshoots the start), under (width of a black line below) */
function pen(p, o = {}) {
  const q = sample(p, o.curve, o.closed), s = (o.s || 1) + F * 31, a = (o.a ?? 1.25) * boil; let d = 0;
  const r = q.map((v, i) => { if (i) d += Math.hypot(v[0] - q[i - 1][0], v[1] - q[i - 1][1]); const x = v[0] + noise(d / 24, s) * a, y = v[1] + noise(d / 24, s + 9) * a; return warp ? warp(x, y) : [x, y]; });
  const trace = (v, shut) => { g.beginPath(); g.moveTo(v[0][0], v[0][1]); for (let i = 1; i < v.length - 1; i++) g.quadraticCurveTo(v[i][0], v[i][1], (v[i][0] + v[i + 1][0]) / 2, (v[i][1] + v[i + 1][1]) / 2); const e = v[v.length - 1]; shut ? g.closePath() : g.lineTo(e[0], e[1]); };
  if (o.fill) { trace(r, true); g.fillStyle = o.fill; g.fill(); }
  if (o.closed) { const k = Math.min(4, r.length - 1); for (let i = 1; i <= k; i++) r.push([r[i][0] + i * .5 + 1, r[i][1] - i * .7]); }   /* a hand never meets its own start */
  g.lineCap = g.lineJoin = 'round'; trace(r);
  if (o.under) { g.strokeStyle = o.uc || BG; g.lineWidth = o.under; g.stroke(); }
  if (o.w !== 0) { g.strokeStyle = o.col || INK; g.lineWidth = (o.w || 3) * (1 + .1 * (hash((o.s || 1) + F) - .5)); g.stroke(); }
}
const oval = (x, y, rx, ry, rot = 0, from = 0, to = 6.2832, n = 14) => { const p = [], c = Math.cos(rot), s = Math.sin(rot), full = to - from > 6.28; for (let i = 0; i < (full ? n : n + 1); i++) { const t = from + (to - from) * i / n, u = Math.cos(t) * rx, v = Math.sin(t) * ry; p.push(x + u * c - v * s, y + u * s + v * c); } return p; };
const ring = (x, y, rx, ry, o = {}) => pen(oval(x, y, rx, ry, o.rot, (o.s || 1) * 1.7 % 6.28, (o.s || 1) * 1.7 % 6.28 + 6.28319), { curve: 1, closed: 1, ...o });
const arc = (x, y, rx, ry, a, b, o = {}) => pen(oval(x, y, rx, ry, o.rot, a, b, 9), { curve: 1, ...o });
/* a tube: outlined limb */
const tube = (p, w, o = {}) => { pen(p, { ...o, w: w + 5.4 }); pen(p, { ...o, w: w, col: o.fill || BG }); };
function write(txt, x, y, h, o = {}) {                          /* x: left, or the middle with o.mid */
  txt = String(txt); if (o.mid) x -= penWidth(txt, h) / 2; const k = h / 6; let i = 0;
  for (const ch of txt) {
    const r = (hash(i * 3.1 + (o.s || 2)) - .5) * .12, dy = (hash(i * 7.7 + (o.s || 2)) - .5) * h * .1, gx = o.grow ? 1 + i * o.grow : 1;
    for (const st of PEN[ch] || []) { const p = []; for (let j = 1; j < st.length; j += 2) { const u = st[j] * k * gx, v = (st[j + 1] - 3) * k * gx; p.push(x + u - v * r, y + v + u * r + dy); }
      pen(p, { curve: st[0], w: o.w || Math.max(1.7, h * .13), col: o.col, a: Math.min(1, h * .035), s: i * 5 + (o.s || 2), under: o.under }); }
    x += (ADV[ch] || 5.3) * k * gx; i++;
  }
}

/* ------------------------------------------------------------------ the kit, seen from the front */
const FLOOR = 574;
const P = {                                                     /* at: where the stick lands, word: where the noise is written */
  china:{ t:'cym', x:338, y:158, rx:84, ry:17, rot:-.14, hit:[372,150], up:1, word:[300,112], foot:[388,470], plain:1 },
  crash:{ t:'cym', x:766, y:164, rx:94, ry:18, rot:.13, hit:[718,152], up:1, word:[800,112], foot:[828,FLOOR] },
  ride: { t:'cym', x:182, y:268, rx:112, ry:22, rot:-.09, hit:[226,258], up:1, word:[130,212], foot:[168,FLOOR] },
  t15:  { t:'drum', x:466, y:276, rx:66, ry:19, h:68, lugs:4, hit:[470,276], word:[402,238], name:'MID TOM' },
  t14:  { t:'drum', x:634, y:276, rx:62, ry:18, h:60, lugs:4, hit:[630,276], word:[700,238], name:'HIGH TOM' },
  kick: { t:'kick', x:550, y:452, r:118 },
  t18:  { t:'drum', x:326, y:392, rx:88, ry:24, h:126, lugs:5, hit:[332,392], word:[236,352], legs:1, name:'FLOOR TOM' },
  snare:{ t:'drum', x:752, y:392, rx:76, ry:21, h:44, lugs:5, hit:[748,392], word:[864,382], stand:1 },
  hat:  { t:'hat', x:900, y:322, rx:80, ry:15, hit:[862,312], word:[930,274], foot:[900,FLOOR] }
};
for (const k in P) Object.assign(P[k], { f:0, v:0, at:-9, name:P[k].name || k.toUpperCase(), side:1 });
P.hat.name = 'HI-HAT';
const WORD = { snare:'BA', rim:'KLACK', stick:'TOCK', hat:'TS', hatloose:'TSS', hatopen:'TSSS', hatfoot:'TS', t14:'DUM', t15:'DUM', t18:'DOMM', crash:'TSSSS', ride:'DING', bell:'PLING', china:'KSSH' };
const OF = { rim:'snare', stick:'snare', hatopen:'hat', hatloose:'hat', hatfoot:'hat', bell:'ride' }, ROW = { snare:0, kick:1, t14:1, t15:1, t18:1 };
const rows = [0, 0, 0];
let sel = 'snare', hover = null, words = [], openAt = -9, excited = 0, gaze = [0, 0], lastAny = 0;

const shade = f => { const a = Math.min(1, f * 1.25); const c = [6, 6, 6].map((v, i) => Math.round(v + ([246, 245, 241][i] - v) * a)); return `rgb(${c})`; };
const inner = p => p.f > .42 ? BG : INK;
/* SAG in the picture: cymbals hang like wet cardboard, drums slump into themselves */
const sagOf = k => Snd.of(k).SAG, seen = {}; const ease = (k, v) => seen[k] = (seen[k] ?? v) + (v - (seen[k] ?? v)) * .12;
const hang = (cx, rx, a) => (x, y) => { const u = (x - cx) / rx; return [x, y + a * u * u]; };
const slump = (p, a) => (x, y) => { const u = Math.max(-1, Math.min(1, (x - p.x) / p.rx)), t = Math.max(0, Math.min(1, (y - p.y + p.ry) / (p.h + p.ry))); return [x + (x - p.x) * .10 * a * Math.sin(t * 3.14) + a * 5 * (1 - t), y + a * (9 * (1 - u * u) * (1 - t) + 5 * u * (1 - t) + 4)]; };
const line = k => hover === k ? 4.2 : 3;
function cymbal(k) {
  warp = hang(P[k].x, P[k].rx, ease(k, sagOf(k)) * 26); cymbalAt(k); warp = null;
}
function cymbalAt(k) {
  const p = P[k], e = now - p.at, rot = p.rot + (calm ? 0 : Math.exp(-e / .55) * Math.sin(e * 19) * .2 * p.v * p.side), y = p.y;
  ring(p.x, y, p.rx, p.ry, { rot, fill: shade(p.f), w: line(k), s: p.x });
  const c = inner(p);
  if (k === 'china') { ring(p.x, y, p.rx * .78, p.ry * .72, { rot, col: c, w: 2.2, s: 5 }); for (const u of [-1, 1]) { const ex = p.x + u * p.rx * Math.cos(rot), ey = y + u * p.rx * Math.sin(rot); pen([ex, ey, ex + u * 7, ey - 9], { w: 3, s: 3 + u }); } }
  else { arc(p.x, y, p.rx * .76, p.ry * .72, .25, 1.5, { rot, col: c, w: 2, s: 11 }); arc(p.x, y, p.rx * .52, p.ry * .5, 1.7, 2.9, { rot, col: c, w: 2, s: 12 }); arc(p.x, y, p.rx * .7, p.ry * .68, 3.5, 4.2, { rot, col: c, w: 1.8, s: 13 }); }
  arc(p.x, y - 2, p.rx * .2, p.ry * .75, 3.1, 6.3, { rot, col: c, w: 2.4, s: 14 });
  if (Snd.mix.AGE > 1) { const u = k === 'crash' ? -1 : 1, C = Math.cos(rot), Z = Math.sin(rot), q = (r, h) => [p.x + u * p.rx * r * C - h * Z, y + u * p.rx * r * Z + h * C]; pen([...q(.93, 5), ...q(.8, 1), ...q(.72, 5), ...q(.58, 1)], { col: c, w: 2.4, s: 17 }); }   /* a crack from the rim */
  pen([p.x, y - p.ry * .7, p.x + 1, y - p.ry * .7 - 13], { w: 3, s: 15 }); ring(p.x + 1, y - p.ry * .7 - 13, 5, 3.4, { w: 2.2, fill: BG, s: 16 });
}
function stand(x, y, fx, fy, o = {}) {
  pen([x, y, x + (fx - x) * .15, y + (fy - y) * .3, fx, fy - 46], { curve: 1, w: 3, s: x }); if (!o.plain) { pen([fx, fy - 48, fx - 34, fy], { s: x + 1 }); pen([fx, fy - 48, fx + 32, fy + 1], { s: x + 2 }); pen([fx, fy - 50, fx + 3, fy - 8], { w: 2.4, s: x + 3 }); }
  if (!o.plain || 1) { const my = y + (fy - y) * .42, mx = x + (fx - x) * .4; ring(mx, my, 6, 5, { w: 2.2, fill: BG, s: x + 4 }); }
}
function drum(k) {
  warp = slump(P[k], ease(k, sagOf(k)) * 1.0); drumAt(k); warp = null;
}
function drumAt(k) {
  const p = P[k], e = now - p.at, b = calm ? 0 : Math.exp(-e / .09) * 6 * p.v, x = p.x, y = p.y + b * .5, { rx, ry, h } = p, c = inner(p), f = shade(p.f);
  const w0 = warp; warp = null; if (p.legs) for (const u of [-.86, .1, .88]) { const lx = x + u * rx, ly = y + h * .55 + (1 - u * u) * ry; pen([lx, ly, lx + u * 7, FLOOR + (Math.abs(u) < .5 ? 4 : 0)], { w: 3, s: u * 9 + 4 }); }
  if (p.stand) { pen([x, y + h + ry - 4, x, FLOOR - 40], { s: 41 }); pen([x, FLOOR - 42, x - 40, FLOOR], { s: 42 }); pen([x, FLOOR - 42, x + 38, FLOOR], { s: 43 }); pen([x, y + h + 34, x - 50, y + h + 6], { s: 44 }); pen([x, y + h + 34, x + 50, y + h + 6], { s: 45 }); }
  warp = w0; const base = oval(x, y + h, rx * .985, ry, 0, 0, Math.PI, 9), body = [x + rx, y, ...base, x - rx, y];
  pen(body, { curve: 0, fill: f, w: 0, s: x }); pen([x - rx, y, x - rx * .985, y + h], { w: line(k), s: x + 1 }); pen([x + rx, y, x + rx * .985, y + h], { w: line(k), s: x + 2 }); arc(x, y + h, rx * .985, ry, 0, Math.PI, { w: line(k), s: x + 3 });
  arc(x, y + 11, rx, ry, .06, Math.PI - .06, { col: c, w: 2.2, s: x + 4 }); if (h > 50) arc(x, y + h - 11, rx, ry, .06, Math.PI - .06, { col: c, w: 2.2, s: x + 5 });
  for (let i = 0; i < p.lugs; i++) { const t = .5 + (Math.PI - 1) * i / (p.lugs - 1), lx = x + Math.cos(t) * rx, dy = Math.sin(t) * ry, a = y + 17 + dy, z = y + (h > 50 ? h - 16 : h - 5) + dy; if (h > 90) { pen([lx, a, lx, a + 26], { col: c, w: 4.2, s: i + 60 }); pen([lx, z - 24, lx, z], { col: c, w: 4.2, s: i + 70 }); } else pen([lx, a + 3, lx + 1, z - 3], { col: c, w: 4, s: i + 60 }); }
  ring(x, y, rx, ry, { fill: f, w: line(k), s: x + 6 }); ring(x, y + 1, rx * .87, ry * .8, { col: c, w: 1.8, s: x + 7 });
  if (Snd.mix.AGE && (k === 'snare' || k === 't18' || Snd.mix.AGE > 1)) { const px = x + (k === 't14' || k === 'snare' ? -.34 : .3) * rx, py = y + 2, w = rx * .2; pen([px - w, py - 4, px + w, py + 4], { col: c, w: 5, s: x + 9 }); pen([px - w, py + 4, px + w, py - 4], { col: c, w: 5, s: x + 10 }); }   /* gaffer tape */
  if (e < .3 && !calm) ring(x, y + 1, rx * (.2 + e * 2), ry * (.2 + e * 2), { col: c, w: 2.4, s: x + 8 });
}
function kick() {
  const p = P.kick, e = now - p.at, b = calm ? 0 : Math.exp(-e / .1) * p.v, r = p.r + b * 4, c = inner(p);
  pen([p.x - r * .8, p.y + r * .55, p.x - r * 1.02, FLOOR + 2], { w: 3.4, s: 81 }); pen([p.x + r * .8, p.y + r * .55, p.x + r * 1.02, FLOOR + 2], { w: 3.4, s: 82 });
  const ks = ease('kick', sagOf('kick')); warp = (x, y) => { const v = (y - p.y) / p.r; return [x + (x - p.x) * .07 * ks * Math.max(0, v + .2), y + ks * 7 * (1 - ((x - p.x) / p.r) ** 2) * (v < 0 ? 1 : .15)]; };
  ring(p.x, p.y, r, r, { fill: BG, w: line('kick'), s: 83 }); ring(p.x, p.y, r - 13, r - 13, { fill: shade(p.f), w: 2.6, s: 84 });
  for (let i = 0; i < 10; i++) { const t = i * .6283 + .31, x = Math.cos(t), y = Math.sin(t); pen([p.x + x * (r + 5), p.y + y * (r + 5), p.x + x * (r - 16), p.y + y * (r - 16)], { w: 5, s: 90 + i }); }
  if (e < .22 && !calm) for (const u of [-1, 1]) for (const q of [-.3, 0, .3]) { const t = q + (u < 0 ? Math.PI : 0), a = r + 14 + e * 60, z = a + 12 * (1 - e / .22); pen([p.x + Math.cos(t) * a, p.y + 78 + Math.sin(t) * a * .4, p.x + Math.cos(t) * z, p.y + 78 + Math.sin(t) * z * .4], { w: 3, s: 85 + q }); }
  ['BA', 'DUM', 'TSSS'].forEach((t, i) => { const q = rows[i], hgt = 33 * (1 + .3 * q); write(t, p.x + 2, p.y - 47 + i * 48 - (calm ? 0 : q * 5), hgt, { mid: 1, col: c, s: 20 + i, w: 4.2 + 2.4 * q }); });
  warp = null;
}
function hat() {
  const p = P.hat, e = now - p.at, w = calm ? 0 : Math.exp(-e / .25) * Math.sin(e * 24) * .09 * p.v, gap = 7 + 13 * Math.exp(-Math.max(0, now - openAt) / .9) * (now - openAt < 2.2), c = inner(p), f = shade(p.f), foot = Math.max(0, 1 - e / .12) * (p.kind === 'hatfoot');
  stand(p.x, p.y + 12, ...p.foot); pen([p.x - 12, FLOOR - 3, p.x - 58, FLOOR - 24 + foot * 14, p.x - 64, FLOOR - 16 + foot * 14, p.x - 20, FLOOR + 3], { closed: 1, fill: BG, w: 2.8, s: 101 });
  const hs = ease('hat', sagOf('hat')); warp = hang(p.x, p.rx, hs * 15);
  ring(p.x, p.y + 7, p.rx, p.ry, { fill: f, w: line('hat'), s: 102 }); warp = hang(p.x, p.rx, hs * 21); ring(p.x, p.y - gap + 7, p.rx, p.ry, { rot: w, fill: f, w: line('hat'), s: 103 });
  arc(p.x, p.y - gap + 7, p.rx * .72, p.ry * .68, .3, 1.5, { rot: w, col: c, w: 2, s: 104 }); arc(p.x, p.y - gap + 7, p.rx * .5, p.ry * .5, 1.8, 3, { rot: w, col: c, w: 2, s: 105 }); arc(p.x, p.y - gap + 5, p.rx * .2, p.ry * .8, 3.1, 6.3, { col: c, w: 2.4, s: 106 });
  warp = null; pen([p.x, p.y - gap - 5, p.x, p.y - gap - 34], { w: 3, s: 107 });
}

/* ------------------------------------------------------------------ the drummer: mop of curls, big nose, moustache */
const ARM = [{ s:[500,206], rest:[438,240], d:-1 }, { s:[600,206], rest:[662,240], d:1 }];
ARM.forEach(a => Object.assign(a, { last:{ t:-9, k:null, v:0 }, list:[] }));
const contact = (k, a) => { const p = P[k], r = k === 'hat' ? -(now - openAt < 1 ? 8 : 0) : 0; return [p.hit[0] + (a ? 4 : -4), p.hit[1] + r]; };
const grip = (k, a) => { const up = k && P[k].up, side = k === 'hat' || k === 'snare' || k === 't18' ? 1 : .8; return [a.d * (up ? 74 : 72 * side), up ? -16 : 50]; };
function tip(a, i) {
  let L = a.last, N = null;
  if (Groove.on && a.list.length) { const T = Groove.pos(), n = Groove.len, l = a.list; let j = 0; while (j < l.length && l[j].t <= T) j++;
    const pr = l[(j - 1 + l.length) % l.length], nx = l[j % l.length], c = { ...pr, t: now - (T - pr.t + (j ? 0 : n)) }; if (c.t > L.t) L = c; N = { ...nx, t: now + (nx.t - T) + (j < l.length ? 0 : n) }; if (now - a.last.t < .16) N = null; }
  const s = Math.max(0, now - L.t), idle = !L.k || (s > 1.5 && !N), from = L.k ? contact(L.k, i) : a.rest, gv = grip(L.k, a);
  let c = from, v = gv, lift = (24 + 30 * Math.exp(-s / .13)) * (1 - Math.exp(-s / .035));
  if (idle) { const u = Math.min(1, L.k ? (s - 1.5) / .5 : 1), e = u * u * (3 - 2 * u), r = [a.rest[0], a.rest[1] + (calm ? 0 : Math.sin(now * 2.1 + i) * 3) + asleep * 26]; c = [from[0] + (r[0] - from[0]) * e, from[1] + (r[1] - from[1]) * e]; v = [gv[0] + (a.d * 58 - gv[0]) * e, gv[1] + (-44 - gv[1]) * e]; lift *= 1 - e; }
  if (N) { const dur = Math.min(.26, (N.t - L.t) * .9), u = 1 - (N.t - now) / dur; if (u > 0) { const e = u * u * (3 - 2 * u), to = contact(N.k, i), w = grip(N.k, a); c = [c[0] + (to[0] - c[0]) * e, c[1] + (to[1] - c[1]) * e]; v = [v[0] + (w[0] - v[0]) * e, v[1] + (w[1] - v[1]) * e]; lift = lift * (1 - u * u * u) + Math.sin(Math.PI * Math.min(1, u)) * (18 + 40 * N.v); } }
  const hand = [c[0] - v[0], c[1] - v[1] - lift * .4]; return { tip: [c[0], c[1] - lift], hand };
}
function limb(a, i) {
  const { tip: t, hand: h } = tip(a, i), [sx, sy] = a.s, dx = h[0] - sx, dy = h[1] - sy, d = Math.hypot(dx, dy) || 1, L = Math.max(74, d * .56), k = Math.sqrt(Math.max(0, L * L - d * d / 4)); let nx = -dy / d, ny = dx / d; if (ny * 1 + nx * a.d * .6 < 0) { nx = -nx; ny = -ny; }
  const e = [sx + dx / 2 + nx * k * .8, sy + dy / 2 + ny * k * .8];
  tube([sx, sy, e[0], e[1], h[0], h[1]], 15, { curve: 1, s: 120 + i, a: 1 });
  const ux = t[0] - h[0], uy = t[1] - h[1], u = Math.hypot(ux, uy) || 1, bx = h[0] - ux / u * 24, by = h[1] - uy / u * 24;
  tube([bx, by, t[0], t[1]], 4, { s: 130 + i, a: .7 }); ring(t[0], t[1], 6, 4.6, { rot: Math.atan2(uy, ux), fill: INK, w: 2, s: 132 + i });
  ring(h[0], h[1], 12.5, 11.5, { fill: BG, w: 3, s: 134 + i }); for (const q of [-4, 1.5, 7]) pen([h[0] + q - 1, h[1] - 7, h[0] + q, h[1] + 2], { w: 2, s: 136 + q, a: .6 });
}
let asleep = 0, tired = .6;
function drummer() {
  tired += (Snd.sagAll() - tired) * .1; const T = tired; ARM.forEach(a => a.s[1] = 206 + 15 * T);
  const h = Snd.mix.HAUDRAUF, k = P.kick, nod = calm ? 0 : Math.exp(-(now - k.at) / .11) * 6 * k.v + excited * Math.sin(now * 13) * 1.5, y = 104 + 17 * T + nod + asleep * 12, x = 550 + asleep * 8 + T * 5 + gaze[0] * 3, lean = asleep * .12 + T * .07;
  /* body: singlet with a number */
  pen([526, 158 + nod, 528, 188], { w: 3, s: 140 }); pen([574, 158 + nod, 572, 188], { w: 3, s: 141 });
  pen([516, 186 + 9 * T, 498, 192 + 14 * T, 487, 214 + 14 * T, 494, 262 + 6 * T, 494, 350, 606, 350, 606, 262 + 6 * T, 613, 214 + 14 * T, 602, 192 + 14 * T, 584, 186 + 9 * T], { curve: 1, fill: BG, w: 3, s: 142 }); pen([516, 186 + 9 * T, 526, 206 + 8 * T, 550, 214 + 8 * T, 574, 206 + 8 * T, 584, 186 + 9 * T], { curve: 1, fill: BG, w: 3, s: 143 });
  write('34', 551, 240 + 8 * T, 25, { mid: 1, s: 7, w: 3.6 });
  g.save(); g.translate(x, y); g.rotate(lean); g.scale(1.1, 1.1);
  /* ears, head */
  for (const u of [-1, 1]) arc(u * 47, 2, 10, 13.5, u > 0 ? -1.5 : 1.7, u > 0 ? 1.7 : 4.7, { fill: BG, w: 3, s: 150 + u });
  pen([-46, -22, -47, 8, -40, 36, -20, 54, 0, 58, 20, 54, 40, 36, 47, 8, 46, -22, 26, -46, 0, -50, -26, -46], { curve: 1, closed: 1, fill: BG, w: 3, s: 152 });
  /* bald: a shine on top. With HAUDRAUF up he boils: a vein, then steam from the ears */
  arc(-9, -21, 27, 21, 3.5, 4.5, { w: 2.6, s: 153 }); arc(-9, -21, 27, 21, 4.72, 4.86, { w: 2.6, s: 154 });
  if (h > .45) pen([25, -41, 31, -36, 27, -31, 34, -27, 31, -21], { w: 2.2 + 1.6 * (h - .45), s: 183 });
  if (h > .6 && !calm) for (const u of [-1, 1]) for (let q = 0; q < 2; q++) { const t = (now * 1.1 + q * .5) % 1; g.globalAlpha = 1 - t; ring(u * (66 + t * 26), 2 - t * 20, 5 + t * 8, 4 + t * 7, { w: 2.4, s: 184 + q }); g.globalAlpha = 1; }
  if (Snd.mix.AGE) { pen([-15, -34, -5, -37, 5, -35, 15, -37], { curve: 1, w: 2, s: 186 }); for (const u of [-1, 1]) arc(u * 17, 2, 11, 7, .5, 2.6, { w: 1.9, s: 187 + u }); }
  if (Snd.mix.AGE > 1) { pen([-12, -41, 0, -43, 12, -41], { curve: 1, w: 2, s: 189 }); for (const u of [-1, 1]) for (const q of [-1, 1]) pen([u * 30, -5 + q * 2, u * 38, -6 + q * 6], { w: 2, s: 190 + q + u }); }
  /* eyes follow the stick */
  const open = asleep < .5, hot = excited > .45;
  for (const u of [-1, 1]) { const ex = u * 17, ey = -6;
    if (!open) arc(ex, ey, 8, 4, .1, 3, { w: 2.8, s: 155 + u }); else if (hot && P.crash.at > now - .35) { pen([ex - u * 7, ey - 6, ex + u * 4, ey, ex - u * 7, ey + 6], { w: 3, s: 157 + u }); }
    else { ring(ex, ey, 9.5, 10.5, { fill: BG, w: 2.6, s: 155 + u }); const blink = !calm && (now * .37 % 1) < .02; blink ? pen([ex - 7, ey, ex + 7, ey], { w: 2.6 }) : ring(ex + gaze[0] * 5, ey + gaze[1] * 5, 2.8, 3.2, { fill: INK, w: 2, s: 159 }); const lid = (T * .72 - excited * .5 - h * .3) * 17; if (lid > 2) { pen([ex - 11, ey - 14, ex + 11, ey - 14, ex + 11, ey - 11 + lid, ex - 11, ey - 11 + lid], { closed: 1, fill: BG, col: BG, w: 1, a: 0, s: 160 }); pen([ex - 10, ey - 11 + lid + 1, ex, ey - 11 + lid - 1, ex + 10, ey - 11 + lid + 1], { curve: 1, w: 3, s: 160 + u }); } }
    pen([ex - u * 10, ey - 21 + 17 * h - excited * 4, ex + u * 2, ey - 22 + 5 * h - excited * 6, ex + u * 13, ey - 15 - 8 * h - excited * 3], { curve: 1, w: 5, s: 161 + u }); }
  /* nose, moustache, mouth */
  const my = 31 + excited * 2;
  if (asleep > .5) ring(4, my + 5, 5, 6, { w: 2.6, fill: BG, s: 170 });
  else if (h > .72) { pen([-17, my, 17, my, 15, my + 13, -15, my + 13], { closed: 1, fill: BG, w: 2.8, s: 171 }); for (const q of [-8, 0, 8]) pen([q, my + 1, q, my + 12], { w: 2, s: 172 + q }); pen([-16, my + 6.5, 16, my + 6.5], { w: 2, s: 173 }); }
  else if (excited > .35) { const o = 4 + 7.5 * excited; ring(0, my + 5, 13, o, { fill: BG, w: 3, s: 174 }); arc(0, my + 5 + o * .4, 7, o * .4, 3.3, 6.1, { w: 2, s: 175 }); }
  else pen([-15, my - 1, -8, my + 6 - 3 * T, 2, my + 7 - 3 * T, 11, my + 3 + 2 * T, 16, my - 2 + 5 * T], { curve: 1, w: 3, s: 176 });
  const wag = calm ? 0 : gaze[0] * -5 + Math.sin(now * 12) * 5 * excited, old = ease('old', Snd.mix.AGE), len = 27 + 7 * h + excited * 6 + old * 6, bush = 1 + .35 * h;
  for (let q = -3; q <= 3; q++) { const x0 = q * 4.4, b = 57 - q * q * .7, e = len - Math.abs(q) * 5.5, k = q * bush; pen([x0, b, x0 * .9 + wag * .4 + k, b + e * .5, wag + k * 1.5 + 2, b + e], { curve: 1, w: 3.1, s: 190 + q, a: 1.6 }); }
  pen([-7, 50.5, 7, 50.5], { w: 3.2, s: 199 });
  pen([-6, 4, -11, 15, -5, 21, 5, 21, 11, 15, 6, 4], { curve: 1, fill: BG, w: 3, s: 178 });
  if (h > .3) for (let i = 0; i < 3; i++) { const t = (now * .9 + i * .33) % 1, u = i % 2 ? 1 : -1; pen([u * (58 + t * 16), -26 + i * 12 + t * 22, u * (55 + t * 16), -16 + i * 12 + t * 22], { w: 3.2 * Math.min(1, (h - .2) * 1.7), s: 180 + i }); }
  g.restore();
}

/* ------------------------------------------------------------------ the strip below */
const KITS = ['DRY', 'HALL', 'DARK', 'HARD', 'SNAP']; let kit = 0, drag = null, tipT = 0;
const KNOB = [
  { id:'LEVEL', x:310, y:684, r:23, own:1, def:.75 }, { id:'TUNE', x:399, y:684, r:23, own:1, def:.5 }, { id:'DAMP', x:488, y:684, r:23, own:1, def:0 }, { id:'SAG', x:592, y:675, r:28, own:1, drip:1 },
  { id:'AGE', x:712, y:680, r:24, sw:1 }, { id:'ROOM', x:796, y:684, r:25, def:.4 }, { id:'HAUDRAUF', x:908, y:670, r:35, def:.2, big:1 }, { id:'VOLUME', x:1022, y:684, r:25, def:.75 }];
const AGES = ['NEW', 'OLD', 'DEAD'];
const get = k => k.own ? Snd.of(sel)[k.id] : Snd.mix[k.id];
const set = (k, v) => { if (k.sw) { Snd.mix.AGE = Math.max(0, Math.min(2, Math.round(v))); Snd.knobs(); return; } v = Math.max(0, Math.min(1, v)); if (k.own) Snd.of(sel)[k.id] = v; else { Snd.mix[k.id] = v; Snd.knobs(); } };
function lever(k, i) {                                            /* three positions, the older the lower */
  const { x, y } = k, v = ease('lever', Snd.mix.AGE - 1), hot = hover === k.id;
  pen([x - 11, y - 18, x, y - 24, x + 11, y - 18, x + 11, y + 18, x, y + 24, x - 11, y + 18], { curve: 1, closed: 1, fill: BG, w: hot ? 4 : 3, s: 210 + i });
  for (const q of [-1, 0, 1]) pen([x + 19, y + q * 18, x + 26, y + q * 18], { w: 2.2, s: 206 + q });
  tube([x, y, x + 1, y + v * 24], 8, { s: 208, a: .6 }); ring(x + 1, y + v * 24, 10.5, 9.8, { fill: INK, w: 2.4, s: 209 });
  write(AGES[Snd.mix.AGE], x, 630, 12.5, { mid: 1, s: 61, col: DIM }); write('AGE', x, 731, 12.5, { mid: 1, s: 30 + i });
}
function knob(k, i) {
  if (k.sw) return lever(k, i);
  const v = get(k), a = 2.36 + v * 4.71, c = Math.cos(a), s = Math.sin(a), hot = drag && drag.k === k || hover === k.id, { x, y, r } = k;
  if (k.big) { const p = []; for (let j = 0; j < 28; j++) { const t = j / 28 * 6.2832, q = j % 2 ? r + 5 : r + 8 + v * (7 + 9 * hash(j)); p.push(x + Math.cos(t) * q, y + Math.sin(t) * q * .96); } pen(p, { closed: 1, w: 2.4, s: 200, a: 1 + v * 1.6 }); }
  else if (!k.drip) for (const t of k.id === 'TUNE' ? [2.36, 4.715, 7.07] : [2.36, 7.07]) pen([x + Math.cos(t) * (r + 5), y + Math.sin(t) * (r + 5), x + Math.cos(t) * (r + 11), y + Math.sin(t) * (r + 11)], { w: 2.2, s: 201 + t });
  if (k.drip) { const d = v * 14; pen([x - r, y, x - r * .72, y - r * .72, x, y - r, x + r * .72, y - r * .72, x + r, y, x + r * .8, y + r * .66, x + r * .42, y + r * .8 + d * .25, x + r * .26, y + r * .9 + d, x + r * .06, y + r * .86 + d * .4, x - r * .2, y + r * .95 + d * .15, x - r * .4, y + r * .9 + d * .55, x - r * .6, y + r * .72 + d * .1], { curve: 1, closed: 1, fill: BG, w: hot ? 4 : 3, s: 210 + i }); }
  else ring(x, y, r, r, { fill: BG, w: hot ? 4 : 3, s: 210 + i }); pen([x + c * r * .25, y + s * r * .25, x + c * r * .86, y + s * r * .86], { w: k.big ? 6 : 4.6, s: 220 + i, a: .6 });
  write(drag && drag.k === k ? Math.round(v * 100) : k.id, x, 731, k.big || k.drip ? 14 : 12.5, { mid: 1, s: 30 + i });
}
function strip() {
  pen([26, 602, 300, 605, 640, 601, 1074, 604], { curve: 1, w: 2.6, s: 230 }); pen([250, 624, 252, 738], { w: 2, col: DIM, s: 231 }); pen([664, 624, 662, 738], { w: 2, col: DIM, s: 232 });
  ring(80, 676, 30, 30, { fill: BG, w: hover === 'play' ? 4 : 3, s: 233 }); Groove.on ? pen([70, 666, 90, 666, 90, 686, 70, 686], { closed: 1, fill: INK, s: 234 }) : pen([72, 661, 95, 676, 72, 691], { closed: 1, fill: INK, s: 235 });
  write('GROOVE', 122, 664, 17, { s: 50 }); write(`${Snd.kit ? Snd.kit.bpm : 92} BPM`, 123, 692, 12.5, { s: 51, col: DIM });
  write(P[sel].name, 443, 627, 17, { mid: 1, s: 52 }); KNOB.forEach(knob);
}
function top() {
  pen([48, 30, 36, 41, 48, 52], { w: hover === 'prev' ? 5 : 3.6, s: 240 }); const w = penWidth(KITS[kit], 22); write(KITS[kit], 66, 41, 22, { s: 53 }); pen([84 + w, 30, 96 + w, 41, 84 + w, 52], { w: hover === 'next' ? 5 : 3.6, s: 241 });
  write(Snd.ctx && Snd.shown !== KITS[kit].toLowerCase() ? 'LOADING' : `KIT ${kit + 1}/5`, 66, 69, 11.5, { s: 54, col: DIM });
  ring(1052, 42, 17, 17, { w: 2.8, s: 242 }); write('?', 1053, 42, 17, { mid: 1, s: 55 });
  pen([994, 32, 996, 50, 1000, 54, 1012, 54, 1016, 50, 1018, 32], { closed: 1, w: 2.8, s: 243 }); arc(1018, 41, 8, 7, -1.4, 1.5, { w: 2.6, s: 244 }); for (const q of [1001, 1010]) pen([q, 27, q + 3, 23, q - 1, 19, q + 2, 15], { curve: 1, w: 2, s: q });
  write('SWTDR34MZ', 968, 585, 11, { s: 56, col: DIM });
}

/* ------------------------------------------------------------------ hits */
function show(name, v) {                                        /* only the picture: called when the sound is heard */
  const k = OF[name] || name, p = P[k]; p.v = v; p.at = now; p.kind = name; p.side = Math.random() < .5 ? -1 : 1; lastAny = now;
  if (name === 'hatopen') openAt = now; else if (k === 'hat') openAt = -9;
  rows[ROW[k] ?? 2] = Math.max(rows[ROW[k] ?? 2], .35 + .65 * v); excited = Math.max(excited, v * (k === 'crash' || k === 'china' ? 1 : k === 'hat' ? .3 : .72));
  if (p.word) { words = words.filter(w => w.k !== k); words.push({ k, txt: WORD[name], x: p.word[0], y: p.word[1], t: now, h: (k === 'hat' ? 11 : 15) + 13 * v, life: k === 'crash' || k === 'china' ? .8 : .38, r: Math.random() * 99 }); }
}
function choose(k, t, state) {                                  /* which hand? the nearer one, unless it is busy */
  let best = 0, cost = 1e9; ARM.forEach((a, i) => { const s = state[i], dt = t - s.t; let c = Math.abs(P[k].hit[0] - a.s[0]) + (dt < .03 ? 2000 : dt < .1 && s.k !== k ? 260 : 0) + (s.k === k && dt < .24 ? 170 : 0); if (c < cost) { cost = c; best = i; } }); state[best] = { t, k }; return best;
}
function hit(name, v) {
  Snd.start().then?.(() => {}); wake(); const k = OF[name] || name; v = Math.max(.05, Math.min(1, v + (Math.random() - .5) * .08)); const go = () => { const d = Snd.late(k, v); Snd.play(name, v, Snd.ctx.currentTime + d, k); return d; }; let d = 0; if (Snd.ready) d = go(); else Snd.loading.then(go);
  if (P[k].hit && name !== 'hatfoot') { const i = choose(k, now, ARM.map(a => a.last)); ARM[i].last = { t: now + d, k, v }; }
  sel = k; if (d > .012) setTimeout(() => show(name, v), d * 1000); else show(name, v);
}
const KIND = { h_t:'hat', h_c:'hat', h_l:'hatloose', h_h:'hatopen', h_f:'hatfoot' };
const Groove = { on:false, t0:0, len:1, ev:null, i:0, s:0, n:0,
  time: () => Snd.ctx.currentTime - (Snd.ctx.outputLatency || 0), pos(){ const t = this.time() - this.t0; return ((t % this.len) + this.len) % this.len; },
  async toggle(){ if (this.on) { this.on = false; return; } await Snd.start(); wake();
    this.load(); this.begin(); },
  /* every kit has its own groove */
  load(){ if (this.kit === Snd.kit) return; this.kit = Snd.kit; for (const a of ARM) a.list = [];
    this.len = Snd.kit.len; this.ev = Snd.kit.groove.map(([t, n, v]) => ({ t: Math.max(0, t), n: KIND[n] || n, v })); const st = [{ t:-9 }, { t:-9 }]; for (const e of this.ev) { e.k = OF[e.n] || e.n; if (P[e.k].hit && e.n !== 'hatfoot') ARM[choose(e.k, e.t, st)].list.push(e); } },
  begin(){ this.t0 = Snd.ctx.currentTime + .12; this.s = 0; this.q = []; if (!this.on) { this.on = true; this.pump(); } },
  at(i){ const n = this.ev.length; return this.t0 + Math.floor(i / n) * this.len + this.ev[i % n].t; },
  pump(){ if (!this.on) return; const c = Snd.ctx.currentTime; while (this.at(this.s) < c + .3) { const e = this.ev[this.s % this.ev.length], t = this.at(this.s++) + (e.d = Snd.late(e.k, e.v)); Snd.play(e.n, e.v, t, e.k); this.q.push([t, e.n, e.v]); } this.q.sort((a, b) => a[0] - b[0]); setTimeout(() => this.pump(), 40); },
  look(){ const t = this.time(); while (this.q.length && this.q[0][0] <= t) { const [, n, v] = this.q.shift(); show(n, v); } } };
const wake = () => { lastAny = now; };

/* ------------------------------------------------------------------ mouse and keys */
const inOval = (x, y, p, s = 1, oy = 0) => ((x - p.x) / (p.rx * s)) ** 2 + ((y - p.y - oy) / (p.ry * s)) ** 2;
function under(x, y) {
  for (const k of KNOB) if (Math.hypot(x - k.x, y - k.y) < k.r + 9) return { knob: k, id: k.id };
  if (Math.hypot(x - 80, y - 676) < 33 || (y > 644 && x > 110 && x < 240 && y < 706)) return { id: 'play' };
  if (y < 62 && x < 58) return { id: 'prev' }; if (y < 62 && x < 110 + penWidth(KITS[kit], 22) && x > 74 + penWidth(KITS[kit], 22)) return { id: 'next' };
  if (y > 600) return null;
  let p = P.hat; if (inOval(x, y, p, 1.05, 2) < 1.6 && Math.abs(x - p.x) < p.rx + 4) return { id:'hat', n: Math.abs(x - p.x) > p.rx * .55 ? 'hatopen' : 'hat' }; if (Math.hypot(x - p.x + 38, y - FLOOR + 10) < 34) return { id:'hat', n:'hatfoot' };
  for (const k of ['snare', 't18']) { p = P[k]; const q = inOval(x, y, p); if (q < 1.12) return { id: k, n: k === 'snare' && q > .62 ? 'rim' : k }; if (Math.abs(x - p.x) < p.rx && y > p.y && y < p.y + p.h + p.ry * .8) return { id: k, n: k === 'snare' ? 'stick' : k }; }
  if (Math.hypot(x - P.kick.x, y - P.kick.y) < P.kick.r + 4) return { id:'kick', n:'kick' };
  for (const k of ['t14', 't15']) { p = P[k]; if (inOval(x, y, p) < 1.12 || (Math.abs(x - p.x) < p.rx && y > p.y && y < p.y + p.h + p.ry * .8)) return { id: k, n: k }; }
  for (const k of ['crash', 'china', 'ride']) { p = P[k]; if (((x - p.x) / (p.rx + 6)) ** 2 + ((y - p.y - (x - p.x) * p.rot) / (p.ry + 9)) ** 2 < 1) return { id: k, n: k === 'ride' && Math.abs(x - p.x) < 24 ? 'bell' : k }; }
  return null;
}
const where = e => { const r = cv.getBoundingClientRect(); return [(e.clientX - r.left) * W / r.width, (e.clientY - r.top) * H / r.height]; };
cv.addEventListener('pointerdown', e => { cv.focus({ preventScroll: true }); const [x, y] = where(e), u = under(x, y); Snd.start(); if (!u) return; e.preventDefault();
  if (u.knob && u.knob.sw) { const d = y - u.knob.y; set(u.knob, Math.abs(d) < 9 ? (Snd.mix.AGE + 1) % 3 : d < 0 ? 0 : 2); }
  else if (u.knob) { if (e.detail === 2 || now - tipT < .3 && drag0 === u.knob) set(u.knob, u.knob.def ?? Snd.START[sel]); tipT = now; drag0 = u.knob; drag = { k: u.knob, y, v: get(u.knob) }; cv.setPointerCapture(e.pointerId); }
  else if (u.id === 'play') Groove.toggle(); else if (u.id === 'prev' || u.id === 'next') { kit = (kit + (u.id === 'next' ? 1 : 4)) % 5; Snd.use(KITS[kit].toLowerCase()).then(() => { if (Groove.on && Snd.kit && Snd.kit !== Groove.kit) { Groove.load(); Groove.begin(); } }).catch(() => 0); } else hit(u.n, .88); });
let drag0 = null;
cv.addEventListener('pointermove', e => { const [x, y] = where(e); if (drag) { set(drag.k, drag.v + (drag.y - y) / (e.shiftKey ? 700 : 170)); return; } const u = under(x, y); hover = u && u.id; cv.style.cursor = u ? (u.knob ? 'ns-resize' : 'pointer') : 'default'; });
for (const n of ['pointerup', 'pointercancel']) cv.addEventListener(n, () => drag = null);
cv.addEventListener('pointerleave', () => hover = null);
cv.addEventListener('wheel', e => { const [x, y] = where(e), u = under(x, y); if (u && u.knob) { e.preventDefault(); set(u.knob, get(u.knob) - Math.sign(e.deltaY) * (u.knob.sw ? -1 : .03)); } }, { passive: false });
const KEY = { a:'kick', s:'snare', d:'rim', f:'hat', g:'hatopen', h:'t14', j:'t15', k:'t18', l:'crash', p:'ride', o:'china', i:'bell', v:'hatfoot', w:'stick' };
addEventListener('keydown', e => { if (e.repeat || e.ctrlKey || e.metaKey || e.altKey) return; if (e.key === ' ') { e.preventDefault(); Groove.toggle(); return; } const n = KEY[e.key.toLowerCase()]; if (n) hit(n, e.shiftKey ? .4 : .88); });

/* ------------------------------------------------------------------ every frame */
function draw(t, dt) {
  now = t; F = calm ? 0 : Math.floor(t * 7) % 4; boil = 1 + .7 * Snd.mix.HAUDRAUF * (excited + .2);
  if (Groove.on) Groove.look();
  for (const k in P) { const p = P[k], e = t - p.at; p.f = e < .09 ? .6 + .4 * p.v : (.6 + .4 * p.v) * Math.exp(-(e - .09) / .13); if (p.f < .02) p.f = 0; } for (let i = 0; i < 3; i++) rows[i] *= Math.exp(-dt / .13); excited *= Math.exp(-dt / .35);
  const sleepy = t - lastAny > 16 && !Groove.on; asleep += ((sleepy ? 1 : 0) - asleep) * Math.min(1, dt * (sleepy ? 1.2 : 14));
  if (asleep > .9 && (!words.length || t - words[words.length - 1].t > 1.4)) words.push({ k:'z', txt:'Z', x: 622, y: 84, t, h: 20, life: 2.6, r: Math.random() * 9 });
  const L = ARM.map(a => a.last).concat(P.kick.at > 0 ? [] : []).sort((a, b) => b.t - a.t)[0]; let lk = null, lt = -9; for (const k in P) if (k !== 'kick' && P[k].at > lt) { lt = P[k].at; lk = k; }
  const target = lk && t - lt < 1.6 ? [(P[lk].x - 550) / 380, (P[lk].y - 130) / 260] : [0, .35]; for (const i of [0, 1]) gaze[i] += (Math.max(-1, Math.min(1, target[i])) - gaze[i]) * Math.min(1, dt * 16);
  g.fillStyle = BG; g.fillRect(0, 0, W, H);
  pen([34, FLOOR + 4, 150, FLOOR + 2], { w: 2, col: DIM, s: 250 }); pen([432, FLOOR + 5, 668, FLOOR + 4], { w: 2, col: DIM, s: 251 });
  for (const k of ['china', 'crash', 'ride']) stand(P[k].x, P[k].y, ...P[k].foot, P[k]);
  drummer(); pen([500, 330, 520, 352], { s: 253 }); pen([600, 330, 582, 352], { s: 254 });
  drum('t15'); drum('t14'); kick(); drum('t18'); drum('snare'); hat(); cymbal('china'); cymbal('crash'); cymbal('ride');
  ARM.forEach(limb);
  words = words.filter(w => t - w.t < w.life);
  for (const w of words) { const u = (t - w.t) / w.life, z = w.k === 'z', s = z ? .6 + u * .9 : Math.min(1, .55 + u * 4) , al = u > .7 ? (1 - u) / .3 : 1; g.globalAlpha = al; const x = w.x + (z ? u * 34 : 0), y = w.y - u * (z ? 50 : 10), o = { mid: 1, s: w.r, grow: w.txt.length > 3 ? .07 : 0, w: Math.max(2.4, w.h * .17) }; if (!z) write(w.txt, x, y, w.h * s, { ...o, w: o.w + 7, col: BG }); write(w.txt, x, y, w.h * s, o); g.globalAlpha = 1; }
  strip(); top();
}
function size() { const r = cv.getBoundingClientRect(), d = Math.min(2.5, devicePixelRatio || 1); cv.width = Math.round(r.width * d); cv.height = Math.round(r.width * d * H / W); }
const watch = new ResizeObserver(size); watch.observe(cv); size();
let prev = 0; const loop = ms => { const t = ms / 1000; g.setTransform(cv.width / W, 0, 0, cv.height / H, 0, 0); draw(t, Math.min(.05, t - prev)); prev = t; requestAnimationFrame(loop); };
lastAny = performance.now() / 1000; requestAnimationFrame(loop);
window.PANEL = { hit, show, P, ARM, Groove, words: () => words, under, stop: () => 0 };
}
