/* Sound of the preview: one file with all hits, the knobs, and SAG: every drum gives way in its own manner.
   Every kit brings its own strokes, its own room and its own SAG (kit-*.json, the same tables the plugin will use). */
const Snd = {
  ctx:null, ready:false, last:{}, open:null, off:0, hand:{}, foot:0, name:'dry', have:{},
  mix:{ROOM:.4, HAUDRAUF:.2, VOLUME:.75, AGE:1},                /* AGE: 0 new, 1 old, 2 dead */
  piece:{},                                                    /* name -> {LEVEL,TUNE,DAMP,SAG} */
  START:{ kick:.55, snare:.7, hat:.8, t14:.7, t15:.7, t18:.7, crash:.6, ride:.6, china:.6 },
  async start(){
    if (this.ctx) { if (this.ctx.state === 'suspended') this.ctx.resume(); return this.loading; }
    const c = this.ctx = new (window.AudioContext || window.webkitAudioContext)();
    const g = v => { const n = c.createGain(); n.gain.value = v; return n; };
    this.bus = g(1); this.pre = g(1); this.post = g(1); this.out = g(.7); this.send = g(0); this.own = {}; this.dull = {};
    const f = (type, hz, q) => { const n = c.createBiquadFilter(); n.type = type; n.frequency.value = hz; if (q !== undefined) n.Q.value = q; return n; };
    for (const k in this.START) { this.own[k] = g(1); this.dull[k] = f('lowpass', 19000, -4.15); this.own[k].connect(this.dull[k]).connect(this.bus); }          /* one lane per drum: a hard stroke can pull the others down, and each skin or cymbal gets dull in its own way */
    this.smear = Array.from({ length: 6 }, () => f('allpass', 21000, 1.1)); this.up = f('highshelf', 2600); this.down = f('highshelf', 2600); this.far = f('lowpass', 5200, -3);
    this.shape = c.createWaveShaper(); const k = new Float32Array(2049);
    for (let i = 0; i < 2049; i++) { const x = (i / 1024 - 1) * 4; k[i] = Math.tanh(x + .12) - Math.tanh(.12); }
    this.shape.curve = k; this.shape.oversample = '4x';
    const quarter = g(.25), room = this.room = c.createConvolver(); room.normalize = false;
    const lim = c.createDynamicsCompressor(); lim.threshold.value = -3; lim.ratio.value = 20; lim.attack.value = .001; lim.release.value = .08; lim.knee.value = 2;
    this.smear.reduce((a, n) => a.connect(n), this.bus).connect(this.up).connect(this.pre).connect(quarter).connect(this.shape).connect(this.post).connect(this.down).connect(this.out);
    this.send.connect(room).connect(this.far).connect(this.out);
    const tape = c.createDelay(.05); tape.delayTime.value = .006; this.wow = [];                 /* a worn tape: slow wow, a little flutter */
    for (const [f, a] of [[.47, .0011], [.83, .0006], [6.3, .000035]]) { const o = c.createOscillator(), d = g(0); o.frequency.value = f; o.connect(d).connect(tape.delayTime); o.start(); this.wow.push([d, a]); }
    this.out.connect(tape).connect(lim).connect(c.destination);
    this.knobs();
    return this.loading = this.use(this.name);
  },
  fetch(n){                                                                                  /* one kit, loaded once */
    return this.have[n] ||= (async () => {
      const [kit, a] = await Promise.all([fetch(`kit-${n}.json`).then(r => r.json()), fetch(`kit-${n}.mp3`).then(r => { if (!r.ok) throw Error(n); return r.arrayBuffer(); })]);
      const c = this.ctx, buf = await c.decodeAudioData(a), d = buf.getChannelData(0); let i = 0; while (i < d.length && Math.abs(d[i]) < .15) i++;   /* the click at .1 s shows how much silence the decoder added */
      const off = i / buf.sampleRate - kit.mark, sr = buf.sampleRate, [at, len, peak] = kit.ir, ir = c.createBuffer(2, Math.floor(len * sr), sr);
      for (let ch = 0; ch < 2; ch++) { const from = buf.getChannelData(ch), to = ir.getChannelData(ch), o = Math.round((at + off) * sr); for (let k = 0; k < to.length; k++) to[k] = (from[o + k] || 0) * peak; }
      return { kit, buf, off, ir };
    })().catch(e => { delete this.have[n]; throw e; });
  },
  async use(n){                                                                              /* change the kit; the old one plays until the new one is there */
    this.name = n; if (!this.ctx) return; const s = await this.fetch(n); if (this.name !== n) return;
    this.kit = s.kit; this.buf = s.buf; this.off = s.off; this.room.buffer = s.ir; this.last = {}; this.shown = n;
    for (const k in this.START) { this.START[k] = s.kit.sag[k].amount; this.piece[k] = undefined; }                /* a kit opens with its own knobs */
    this.ready = true; this.knobs();
  },
  sagAll(){ const s = Object.keys(this.START); return s.reduce((a, k) => a + this.of(k).SAG, 0) / s.length; },
  knobs(){
    if (!this.ctx) return; const t = this.ctx.currentTime, m = this.mix, h = m.HAUDRAUF;
    this.pre.gain.setTargetAtTime(.8 + 9 * h * h, t, .02);
    this.post.gain.setTargetAtTime(1.18 / (1 + 2.3 * h * h + .5 * h), t, .02);
    this.send.gain.setTargetAtTime(m.ROOM < .01 ? 0 : Math.pow(10, ((this.kit ? this.kit.room : -15.5) + (m.ROOM - .4) * 30) / 20), t, .02);
    this.out.gain.setTargetAtTime(m.VOLUME * m.VOLUME * 1.25, t, .02);
    for (const [d, a] of this.wow) d.gain.setTargetAtTime(a * this.sagAll() / .7 * [0, .5, 1][m.AGE], t, .2);
    if (!this.ready) return; const A = this.kit.age, y = m.AGE;                                 /* AGE: the top goes, the edge of every stroke runs, loud treble gives up first. Nothing is doubled */
    for (const k in this.dull) this.dull[k].frequency.setTargetAtTime(y ? A.dull[k][y - 1] : 19000, t, .02);
    this.smear.forEach((n, i) => n.frequency.setTargetAtTime(i < 3 * y ? A.smear[i] : 21000, t, .02));
    this.up.gain.setTargetAtTime(A.emph[y], t, .02); this.down.gain.setTargetAtTime(-A.emph[y], t, .02); this.far.frequency.setTargetAtTime(A.room[y], t, .02);
  },
  of(p){ return this.piece[p] || (this.piece[p] = {LEVEL:.75, TUNE:.5, DAMP:0, SAG:this.START[p] ?? .6}); },
  /* how late this stroke lands, in seconds. The hand wanders slowly: it is lazy, not random */
  late(piece, vel){
    if (!this.ready) return 0; const p = this.kit.sag[piece], s = this.of(piece).SAG; let z = 0; for (let i = 0; i < 6; i++) z += Math.random(); z = (z - 3) * 1.41;
    const h = this.hand[piece] = .86 * (this.hand[piece] || 0) + .51 * z; return Math.max(0, s * (p.late + p.lazy * (1 - vel) + p.drift * Math.max(-2, Math.min(2, h)))) / 1000;
  },
  play(name, vel, when, piece){
    if (!this.ready) return;
    const c = this.ctx, k = this.of(piece), p = this.kit.sag[piece], sag = k.SAG;
    if (name === 'hat') { this.foot = .86 * this.foot + .5 * (Math.random() * 2 - 1) * 1.7; if (vel + .16 * sag * this.foot > .66) name = 'hatloose'; }      /* the foot is lazy too */
    const all = this.kit.hits[name]; if (!all) return;
    const near = Math.min(...all.map(h => Math.abs(h[0] - vel))), pick = all.filter(h => Math.abs(h[0] - vel) < near + .01);
    let i = Math.floor(Math.random() * pick.length); if (pick.length > 1 && this.last[name] === pick[i][1]) i = (i + 1) % pick.length;
    const [v, at, len] = pick[i]; this.last[name] = pick[i][1];
    const s = c.createBufferSource(), g = c.createGain(), t = Math.max(c.currentTime + .001, when || 0), rate = Math.pow(2, (k.TUNE - .5) * 2 * 7 / 12);
    /* the skin gives way: starts sharp, sinks while it rings */
    const T = len / rate * 1.08;
    s.buffer = this.buf; const at_ = u => rate * Math.pow(2, sag * (p.up * (.35 + .65 * vel) * Math.exp(-u / p.up_t) - p.down * (1 - Math.exp(-u / p.down_t))) / 12);
    s.playbackRate.setValueAtTime(at_(0), t); for (const u of [.008, .018, .03, .045, .065, .09, .13, .19, .28, .42, .65, 1, 1.6, 2.6]) if (u < T) s.playbackRate.linearRampToValueAtTime(at_(u), t + u);
    const lvl = Math.pow(k.LEVEL / .75, 2) * Math.min(1.6, Math.max(.45, .4 + .6 * vel / v)), b = Math.pow(10, sag * p.bloom / 20), a = lvl / Math.pow(b, .35);
    g.gain.setValueAtTime(a, t); g.gain.setTargetAtTime(a * b, t, p.bloom_t);
    if (k.DAMP > .02) g.gain.setTargetAtTime(0, t + .012, (1.02 - k.DAMP) * .28 * Math.min(2.4, Math.max(.8, T)));
    const e = c.createGain(); e.gain.value = Math.pow(10, (this.kit.send[name] ?? -6) / 20); s.connect(g).connect(this.own[piece]); g.connect(e).connect(this.send); s.start(t, at + this.off, len);
    if (name.startsWith('hat')) { if (this.open) { const o = this.open.gain; o.cancelScheduledValues(t); o.setTargetAtTime(0, t, (.02 + sag * p.glue) / 2.2); } this.open = g; }      /* the old stroke sticks under the new one */
    const pull = p.pull * sag * vel * vel; if (pull > .1) for (const o in this.own) if (o !== piece) { const q = this.own[o].gain; q.setTargetAtTime(Math.pow(10, -pull * this.kit.sag[o].give * 1.5 / 20), t, .012); q.setTargetAtTime(1, t + .045, .17); }
  }
};
