/* Sound of the preview: one file with all hits, plus the knobs. */
const Snd = {
  ctx:null, ready:false, last:{}, open:null, off:0,
  mix:{ROOM:.4, HAUDRAUF:.2, VOLUME:.75},
  piece:{},                                   /* name -> {LEVEL,TUNE,DAMP} */
  async start(){
    if (this.ctx) { if (this.ctx.state === 'suspended') this.ctx.resume(); return this.loading; }
    const c = this.ctx = new (window.AudioContext || window.webkitAudioContext)();
    const g = v => { const n = c.createGain(); n.gain.value = v; return n; };
    this.bus = g(1); this.pre = g(1); this.post = g(1); this.out = g(.7); this.send = g(0);
    this.shape = c.createWaveShaper(); const k = new Float32Array(2049);
    for (let i = 0; i < 2049; i++) { const x = (i / 1024 - 1) * 4; k[i] = Math.tanh(x + .12) - Math.tanh(.12); }
    this.shape.curve = k; this.shape.oversample = '4x';
    const quarter = g(.25);
    const room = this.room = c.createConvolver(); room.normalize = false;      /* the dark little room of the kit, see kit.json: ir */
    const lim = c.createDynamicsCompressor(); lim.threshold.value = -3; lim.ratio.value = 20; lim.attack.value = .001; lim.release.value = .08; lim.knee.value = 2;
    this.bus.connect(this.pre).connect(quarter).connect(this.shape).connect(this.post).connect(this.out);
    this.send.connect(room).connect(this.out); this.out.connect(lim).connect(c.destination);
    this.knobs();
    return this.loading = (async () => {
      const [j, a] = await Promise.all([fetch('kit.json').then(r => r.json()), fetch('kit.mp3').then(r => r.arrayBuffer())]);
      this.kit = j; this.buf = await c.decodeAudioData(a);
      const d = this.buf.getChannelData(0); let i = 0; while (i < d.length && Math.abs(d[i]) < .15) i++;   /* the click at .1 s shows how much silence the decoder added */
      this.off = i / this.buf.sampleRate - j.mark;
      const sr = this.buf.sampleRate, [at, len, peak] = j.ir, ir = c.createBuffer(2, Math.floor(len * sr), sr);
      for (let ch = 0; ch < 2; ch++) { const from = this.buf.getChannelData(ch), to = ir.getChannelData(ch), o = Math.round((at + this.off) * sr); for (let k = 0; k < to.length; k++) to[k] = (from[o + k] || 0) * peak; }
      this.room.buffer = ir; this.ready = true;
    })();
  },
  knobs(){
    if (!this.ctx) return; const t = this.ctx.currentTime, m = this.mix, h = m.HAUDRAUF;
    this.pre.gain.setTargetAtTime(.8 + 9 * h * h, t, .02);
    this.post.gain.setTargetAtTime(1.18 / (1 + 2.3 * h * h + .5 * h), t, .02);
    this.send.gain.setTargetAtTime(m.ROOM < .01 ? 0 : Math.pow(10, (-17 + (m.ROOM - .4) * 30) / 20), t, .02);
    this.out.gain.setTargetAtTime(m.VOLUME * m.VOLUME * 1.25, t, .02);
  },
  of(p){ return this.piece[p] || (this.piece[p] = {LEVEL:.75, TUNE:.5, DAMP:0}); },
  play(name, vel, when, piece){
    if (!this.ready) return;
    const c = this.ctx, all = this.kit.hits[name]; if (!all) return;
    const near = Math.min(...all.map(h => Math.abs(h[0] - vel))), pick = all.filter(h => Math.abs(h[0] - vel) < near + .01);
    let i = Math.floor(Math.random() * pick.length); if (pick.length > 1 && this.last[name] === pick[i][1]) i = (i + 1) % pick.length;
    const [v, at, len] = pick[i]; this.last[name] = pick[i][1];
    const s = c.createBufferSource(), g = c.createGain(), k = this.of(piece), t = Math.max(c.currentTime, when || 0), rate = Math.pow(2, (k.TUNE - .5) * 2 * 7 / 12);
    s.buffer = this.buf; s.playbackRate.value = rate; const lvl = Math.pow(k.LEVEL / .75, 2) * Math.min(1.6, Math.max(.45, .4 + .6 * vel / v));
    g.gain.setValueAtTime(lvl, t); const dur = len / rate;
    if (k.DAMP > .02) g.gain.setTargetAtTime(0, t + .012, (1.02 - k.DAMP) * .28 * Math.min(2.4, Math.max(.8, dur)));
    const e = c.createGain(); e.gain.value = Math.pow(10, (this.kit.send[{ hatopen: 'hato', hatfoot: 'hatf' }[name] || name] ?? -6) / 20); s.connect(g).connect(this.bus); g.connect(e).connect(this.send); s.start(t, at + this.off, len);
    if (name.startsWith('hat')) { if (this.open) this.open.gain.setTargetAtTime(0, t, .008); this.open = name === 'hatopen' ? g : null; }
  }
};
