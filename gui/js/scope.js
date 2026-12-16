/* =====================================================================
   MALFUNCTION GUI — CRT VIZUALIZACIJE
   Preview simulacija. Kada host šalje {type:'scope', data:[...]}
   glavni osciloskop crta prave odbirke umjesto simulacije.
   ===================================================================== */
(() => {
  const { Params: P, Bridge, C } = MF;
  const fr = x => x - Math.floor(x);
  const hash = n => fr(Math.sin(n * 12.9898) * 43758.5453);
  let hostScope = null, hostScopeT = 0;
  Bridge.on('scope', m => { hostScope = m.data; hostScopeT = performance.now(); });

  /* Efektivni "malfunction" nivo = makro × mod × state */
  MF.amount = function () {
    const m = id => P.get('macro.' + id) || 0;
    const mode = P.get('mode.malfunction') ? 1 : .35;
    const st = P.get('state.current') || 0, si = P.get('state.intensity') ?? .6;
    const add = [0, .25, .4, .75, .1][st] * si;
    return { instab: Math.min(1, m('instability') * mode + add), destr: Math.min(1, m('destruction') * mode + (st >= 2 && st < 4 ? add : 0)), frag: Math.min(1, m('fragment') * mode + (st === 3 ? add : 0)),
      chaos: Math.min(1, m('chaos') * mode + add * .6), fb: Math.min(1, m('feedback') * mode), decay: m('decay') };
  };

  function osc(w, ph, pw = .5) {
    const f = fr(ph);
    switch (w) { case 0: return 1 - 2 * f; case 1: return f < .5 ? 1 : -1; case 2: return 1 - 4 * Math.abs(f - .5); case 3: return Math.sin(ph * 6.2832); default: return f < pw * .5 ? 1 : -1; }
  }

  const Scope = MF.Scope = {};

  Scope.main = function (ctx, w, h, t) {
    C.grid8(ctx, w, h);
    const a = MF.amount(), wave = P.get('e1.oscA.wave') || 0, cyc = P.get('main.timebase') || 3, pw = P.get('e1.oscA.pw') ?? .5;
    const N = w, ys = new Float32Array(N);
    const live = hostScope && performance.now() - hostScopeT < 300;
    for (let i = 0; i < N; i++) {
      const x = i / N;
      if (live) { ys[i] = hostScope[Math.floor(x * hostScope.length)] || 0; continue; }
      let ph = x * cyc + t * .00004 * (1 + a.chaos);
      ph += a.instab * (.06 * Math.sin(t * .0021 + x * 7) + .025 * Math.sin(t * .013 + x * 41));
      let y = osc(wave, ph, pw * 2);
      if (wave === 3 || wave === 2) y *= 1; else y *= .85;
      const g = 1 + a.fb * 5; y = Math.tanh(y * g) / Math.tanh(g);
      if (a.fb > .55) y = Math.sin(y * (1 + (a.fb - .55) * 6) * 1.5708);
      y += (hash(i * .37 + Math.floor(t / 40)) - .5) * a.chaos * .45;
      y *= 1 - a.decay * .85 * fr(x * cyc);
      ys[i] = y;
    }
    if (!live) {
      const hold = 1 + Math.floor(a.destr * 14), lv = Math.pow(2, 7 - a.destr * 5.5);
      for (let i = 0; i < N; i++) { const j = i - i % hold; ys[i] = a.destr > .02 ? Math.round(ys[j] * lv) / lv : ys[i]; }
      const seg = Math.floor(t / 220);
      for (let i = 0; i < N; i++) { const s = Math.floor(i / N * 26); const hh = hash(s * 3.1 + seg * 7.7);
        if (hh < a.frag * .45) ys[i] = 0; else if (hh < a.frag * .7) ys[i] = ys[Math.max(0, i - 40)]; }
    }
    const amp = h * .34, pts = [];
    for (let i = 0; i < N; i += 1) pts.push([i, h / 2 - ys[i] * amp]);
    C.trace(ctx, pts);
    const small = w < 320;
    ctx.font = (small ? '7.5px ' : '10px ') + getComputedStyle(document.body).getPropertyValue('--font-mono');
    ctx.fillStyle = 'rgba(143,247,201,.7)';
    const st = MF.STATES[P.get('state.current') || 0];
    if (small) {
      ctx.fillText(['SAW', 'SQR', 'TRI', 'SIN', 'PLS'][wave] + ' · ' + (live ? 'HOST' : 'SIM'), 5, 10);
      ctx.textAlign = 'right'; ctx.fillText(st, w - 5, 10); ctx.fillText(P.get('mode.malfunction') ? 'MALF' : 'MUSIC', w - 5, h - 5); ctx.textAlign = 'left';
    } else {
      ctx.fillText(`CH1  ${['SAW', 'SQR', 'TRI', 'SIN', 'PLS'][wave]}  ·  ${cyc} CYC/SCR`, 10, 16);
      ctx.textAlign = 'right'; ctx.fillText((live ? 'HOST ' : 'SIM ') + st, w - 10, 16);
      ctx.fillText(P.get('mode.malfunction') ? 'MALFUNCTION' : 'MUSICAL', w - 10, h - 10); ctx.textAlign = 'left';
      ctx.fillText(`INST ${(a.instab * 10).toFixed(1)}  DSTR ${(a.destr * 10).toFixed(1)}  FRAG ${(a.frag * 10).toFixed(1)}  CHAO ${(a.chaos * 10).toFixed(1)}  FB ${(a.fb * 10).toFixed(1)}`, 10, h - 10);
    }
  };

  Scope.grains = function (ctx, w, h, t) {
    C.grid8(ctx, w, h, 8, 4);
    const pos = P.get('e2.pos'), sc = P.get('e2.scatter'), dens = P.get('e2.density'), size = P.get('e2.size'), frz = P.get('e2.freeze'), rev = P.get('e2.reverse');
    ctx.strokeStyle = 'rgba(79,211,160,.35)'; ctx.lineWidth = 1; ctx.beginPath();
    for (let i = 0; i < w; i++) { const y = h / 2 - (Math.sin(i * .09) * .5 + Math.sin(i * .023) * .3 + Math.sin(i * .31) * .15) * h * .32; i ? ctx.lineTo(i, y) : ctx.moveTo(i, y); } ctx.stroke();
    const n = Math.min(60, Math.round(dens / 3) + 2), slot = frz ? 0 : Math.floor(t / 90);
    for (let k = 0; k < n; k++) {
      const r = MF.rng(slot * 131 + k), cx = (pos + (r() - .5) * sc * 1.2) * w, gw = Math.max(3, size / 500 * w * .9), life = fr(t / 600 + k / n), a = Math.sin(life * Math.PI);
      const gr = ctx.createLinearGradient(cx - gw / 2, 0, cx + gw / 2, 0);
      gr.addColorStop(0, 'rgba(143,247,201,0)'); gr.addColorStop(.5, `rgba(143,247,201,${.55 * a})`); gr.addColorStop(1, 'rgba(143,247,201,0)');
      ctx.fillStyle = gr; const y = h * .15 + r() * h * .7; ctx.fillRect(cx - gw / 2, y - 5, gw, 10);
      if (rev && k % 3 === 0) { ctx.fillStyle = `rgba(255,177,42,${.6 * a})`; ctx.fillRect(cx - 1, y - 6, 2, 12); }
    }
    ctx.strokeStyle = 'rgba(255,43,23,.8)'; ctx.beginPath(); ctx.moveTo(pos * w, 0); ctx.lineTo(pos * w, h); ctx.stroke();
    ctx.fillStyle = 'rgba(143,247,201,.7)'; ctx.font = '9px monospace'; ctx.fillText(`GRAINS ${n}  ${frz ? 'FROZEN' : 'LIVE'}`, 6, 12);
  };

  Scope.lfo = function (ctx, w, h, t) {
    C.grid8(ctx, w, h, 8, 4);
    const n = P.get('lfo.sel') || 0, sh = P.get(`lfo.${n}.shape`) || 0, rate = P.get(`lfo.${n}.rate`) || 1, ph0 = (P.get(`lfo.${n}.phase`) || 0) / 360;
    const r = MF.rng(P.get(`lfo.${n}.seed`) || 1), rs = Array.from({ length: 40 }, r);
    const f = (x) => { const p = x * 2 + ph0, i = Math.floor(p * 4) % 40;
      switch (sh) { case 0: return Math.sin(p * 6.2832); case 1: return 1 - 4 * Math.abs(fr(p) - .5); case 2: return fr(p) < .5 ? 1 : -1;
        case 3: case 5: return rs[i] * 2 - 1; case 4: { const k = fr(p * 4); return (rs[i] + (rs[(i + 1) % 40] - rs[i]) * (k * k * (3 - 2 * k))) * 2 - 1; }
        case 6: { let s = 0; for (let j = 0; j <= i; j++) s += rs[j] - .5; return Math.max(-1, Math.min(1, s * .5)); }
        default: return Math.sin(p * 6.28 + Math.sin(p * 17.3) * 2) * Math.cos(p * 3.1); } };
    const pts = []; for (let i = 0; i < w; i++) pts.push([i, h / 2 - f(i / w) * h * .38]);
    C.trace(ctx, pts, .6);
    const x = fr(t / 1000 * rate / 2) * w; ctx.fillStyle = '#fff'; ctx.beginPath(); ctx.arc(x, h / 2 - f(x / w) * h * .38, 3, 0, 7); ctx.fill();
  };

  Scope.env = function (ctx, w, h) {
    C.grid8(ctx, w, h, 8, 4);
    const n = P.get('env.sel') || 0, g = k => P.info(`env.${n}.${k}`) ? P.norm(`env.${n}.${k}`) : .5;
    const A = g('a') * .25, D = g('d') * .25, S = P.get(`env.${n}.s`) ?? .6, R = g('r') * .25, top = h * .12, bot = h * .9, sy = bot - (bot - top) * S;
    const x1 = A * w, x2 = x1 + D * w, x3 = w * .72, x4 = Math.min(w - 4, x3 + R * w);
    C.trace(ctx, [[0, bot], [x1, top], [x2, sy], [x3, sy], [x4, bot], [w, bot]], .6);
  };

  let L = { x: .1, y: 0, z: 0 }; const trail = [];
  Scope.lorenz = function (ctx, w, h) {
    ctx.clearRect(0, 0, w, h);
    const s = P.get('chaos.sigma') ?? 10, r = P.get('chaos.rho') ?? 28, b = P.get('chaos.beta') ?? 2.67, dt = .002 + (P.get('chaos.rate') ?? .3) * .01;
    for (let k = 0, K = trail.length ? 10 : 1500; k < K; k++) { const dx = s * (L.y - L.x), dy = L.x * (r - L.z) - L.y, dz = L.x * L.y - b * L.z; L.x += dx * dt; L.y += dy * dt; L.z += dz * dt;
      if (!isFinite(L.x) || Math.abs(L.x) > 500) L = { x: .1, y: 0, z: 0 }; trail.push([w / 2 + L.x * w / 60, h - L.z * h / 58]); }
    while (trail.length > 1400) trail.shift();
    ctx.strokeStyle = 'rgba(143,247,201,.5)'; ctx.lineWidth = 1; ctx.beginPath(); trail.forEach(([x, y], i) => i ? ctx.lineTo(x, y) : ctx.moveTo(x, y)); ctx.stroke();
    const [px, py] = trail[trail.length - 1]; ctx.fillStyle = '#eafff5'; ctx.beginPath(); ctx.arc(px, py, 2.5, 0, 7); ctx.fill();
    MF.chaosOut = L.x / 20;
  };
})();
