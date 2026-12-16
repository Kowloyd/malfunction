/* =====================================================================
   MALFUNCTION GUI — ROUTING PATCH-BAY (SVG)
   Blokovi = aluminijumske pločice, kablovi = banana kablovi (zelena,
   crvena, crna — kao na fotografiji). Kablovi se crtaju iz parametara.
   ===================================================================== */
(() => {
  const { Params: P, svg } = MF;
  const W = 912, H = 664;
  const B = {
    e1: { x: 30, y: 40, w: 180, h: 110, t: 'E1 · UNSTABLE ANALOG', s: 'OSC · NONLIN · FILTER' },
    rhy: { x: 30, y: 300, w: 180, h: 110, t: 'RHYTHM ENGINE', s: '8 DRUM VOICES · SEQ' },
    mod: { x: 30, y: 520, w: 180, h: 100, t: 'CHAOS MOD MATRIX', s: '24 SLOTS' },
    e2: { x: 270, y: 40, w: 180, h: 110, t: 'E2 · GRANULAR', s: 'INTERNAL BUFFER' },
    e3: { x: 270, y: 210, w: 180, h: 110, t: 'E3 · DIGITAL CORRUPT', s: '12 MODULES' },
    e4: { x: 270, y: 380, w: 180, h: 110, t: 'E4 · FEEDBACK', s: 'BOUNDED LOOP' },
    st: { x: 270, y: 540, w: 180, h: 80, t: 'STATE ENGINE', s: 'NORMAL → COLLAPSE' },
    bus: { x: 520, y: 170, w: 140, h: 240, t: 'SYNTH BUS', s: 'SUM · DC · SOFTCLIP' },
    fx: { x: 712, y: 80, w: 170, h: 360, t: 'MASTER FX RACK', s: '8 SLOTS' },
    out: { x: 712, y: 500, w: 170, h: 120, t: 'OUTPUT', s: 'CEILING · LIMIT' }
  };
  const jin = b => [B[b].x, B[b].y + B[b].h / 2], jout = b => [B[b].x + B[b].w, B[b].y + B[b].h / 2];
  const fbo = b => [B[b].x + B[b].w - 30, B[b].y + B[b].h], fbi = b => [B[b].x + 30, B[b].y + B[b].h];
  const COL = { green: '#1d8a4e', red: '#b5121b', black: '#1b1c1e', grey: '#8d9396', amber: '#d48a12' };

  MF.Routing = {
    build() {
      const root = svg('svg', { viewBox: `0 0 ${W} ${H}`, preserveAspectRatio: 'xMidYMid meet', style: 'display:block;flex:1;min-height:0;width:100%;height:100%' });
      const defs = svg('defs');
      defs.innerHTML = `
        <linearGradient id="plate" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#e9eded"/><stop offset=".5" stop-color="#c9cecf"/><stop offset="1" stop-color="#a9afb1"/></linearGradient>
        <linearGradient id="plateD" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#3a5866"/><stop offset="1" stop-color="#22363f"/></linearGradient>
        <filter id="sh" x="-10%" y="-10%" width="120%" height="130%"><feDropShadow dx="0" dy="3" stdDeviation="3" flood-opacity=".45"/></filter>
        <radialGradient id="jk" cx=".4" cy=".35"><stop offset="0" stop-color="#fbfcfc"/><stop offset=".6" stop-color="#9aa1a4"/><stop offset="1" stop-color="#4b5154"/></radialGradient>`;
      root.append(defs);
      // ugravirana mreža pozadine
      const bg = svg('g', { opacity: .35 });
      for (let x = 0; x <= W; x += 24) bg.append(svg('line', { x1: x, y1: 0, x2: x, y2: H, stroke: '#7e8588', 'stroke-width': .4 }));
      for (let y = 0; y <= H; y += 24) bg.append(svg('line', { x1: 0, y1: y, x2: W, y2: y, stroke: '#7e8588', 'stroke-width': .4 }));
      root.append(bg);
      const gB = svg('g'), gC = svg('g'); root.append(gB, gC);

      Object.entries(B).forEach(([k, b]) => {
        const dark = k === 'bus' || k === 'out';
        const g = svg('g', { filter: 'url(#sh)' });
        g.append(svg('rect', { x: b.x, y: b.y, width: b.w, height: b.h, rx: 4, fill: dark ? 'url(#plateD)' : 'url(#plate)', stroke: '#2b3033', 'stroke-width': 1 }));
        g.append(svg('rect', { x: b.x + 8, y: b.y + 8, width: b.w - 16, height: 18, rx: 2, fill: '#1f2326' }));
        const t = svg('text', { x: b.x + 14, y: b.y + 21, fill: '#e6eceb', 'font-size': 10, 'font-weight': 700, 'letter-spacing': 1.5, 'font-family': 'var(--font-stencil)' }); t.textContent = b.t; g.append(t);
        const s = svg('text', { x: b.x + 14, y: b.y + 44, fill: dark ? '#b9cbd0' : '#2a2f33', 'font-size': 8.5, 'letter-spacing': 1.3, 'font-weight': 700, 'font-family': 'var(--font-label)' }); s.textContent = b.s; g.append(s);
        [[b.x + 6, b.y + b.h - 6], [b.x + b.w - 6, b.y + b.h - 6]].forEach(([x, y]) => g.append(svg('circle', { cx: x, cy: y, r: 3, fill: '#9aa1a4', stroke: '#3d4245', 'stroke-width': .6 })));
        if (k === 'fx') for (let i = 0; i < 8; i++) {
          const y = b.y + 60 + i * 36;
          g.append(svg('rect', { x: b.x + 14, y, width: b.w - 28, height: 28, rx: 2, fill: '#0d3b36', stroke: '#000' }));
          const lt = svg('text', { x: b.x + 22, y: y + 18, fill: '#8ff7c9', 'font-size': 9, 'font-family': 'var(--font-mono)' }); lt.dataset.slot = i; g.append(lt);
        }
        const jacks = k === 'mod' || k === 'st' ? [jout(k)] : k === 'e1' || k === 'rhy' ? [jout(k)] : [jin(k), jout(k)];
        if (['e1', 'e2', 'e3', 'e4'].includes(k)) jacks.push(fbo(k), fbi(k));
        jacks.forEach(([x, y], i) => { g.append(svg('circle', { cx: x, cy: y, r: 9, fill: '#17181a' })); g.append(svg('circle', { cx: x, cy: y, r: 6, fill: 'url(#jk)' })); g.append(svg('circle', { cx: x, cy: y, r: 2.4, fill: '#000' })); });
        if (['e1', 'e2', 'e3', 'e4'].includes(k)) { [['FB IN', b.x + 30], ['FB OUT', b.x + b.w - 30]].forEach(([tx, x]) => { const l = svg('text', { x, y: b.y + b.h - 16, 'text-anchor': 'middle', fill: '#4b5256', 'font-size': 7.5, 'font-weight': 700, 'letter-spacing': 1, 'font-family': 'var(--font-label)' }); l.textContent = tx; g.append(l); }); }
        gB.append(g);
      });

      function cable(a, b, color, o = {}) {
        const [x1, y1] = a, [x2, y2] = b, sag = o.sag ?? (40 + Math.abs(x2 - x1) * .18), dx = Math.max(40, Math.abs(x2 - x1) * .35);
        const d = o.loop ? `M${x1} ${y1} C${x1} ${y1 + 70}, ${x2} ${y2 + 70}, ${x2} ${y2}` : `M${x1} ${y1} C${x1 + dx} ${y1 + sag}, ${x2 - dx} ${y2 + sag}, ${x2} ${y2}`;
        const w = o.w || 5;
        gC.append(svg('path', { d, fill: 'none', stroke: 'rgba(0,0,0,.28)', 'stroke-width': w + 2, transform: 'translate(2 4)', 'stroke-linecap': 'round' }));
        gC.append(svg('path', { d, fill: 'none', stroke: color, 'stroke-width': w, 'stroke-linecap': 'round', opacity: o.op ?? 1, 'stroke-dasharray': o.dash || '' }));
        gC.append(svg('path', { d, fill: 'none', stroke: 'rgba(255,255,255,.3)', 'stroke-width': 1.2, transform: 'translate(-1 -1.2)', 'stroke-linecap': 'round', opacity: o.op ?? 1, 'stroke-dasharray': o.dash || '' }));
        [a, b].forEach(([x, y]) => gC.append(svg('circle', { cx: x, cy: y, r: 5.5, fill: color, stroke: 'rgba(0,0,0,.5)' })));
      }
      function render() {
        gC.replaceChildren();
        const E = ['e1', 'e2', 'e3', 'e4'];
        // modulacija i state — tanki isprekidani
        E.forEach(e => cable(jout('mod'), jin(e === 'e1' ? 'e2' : e), COL.amber, { w: 1.6, dash: '4 4', op: .55, sag: 20 }));
        cable(jout('st'), jin('bus'), COL.amber, { w: 1.6, dash: '4 4', op: .55, sag: 10 });
        // audio
        cable(jout('e1'), jin('bus'), COL.green);
        if (P.get('rt.e1gran')) cable(jout('e1'), jin('e2'), COL.grey, { sag: 25 });
        cable(jout('e2'), jin('bus'), COL.green, { sag: 30 });
        if (P.get('rt.buscorr')) cable(jout('bus'), jin('e3'), COL.black, { sag: 120 });
        cable(jout('e3'), jin('bus'), COL.green, { sag: 30 });
        cable(jout('e4'), jin('bus'), COL.green, { sag: 30 });
        if ((P.get('rt.rhyBus') ?? 1) > .01) cable(jout('rhy'), jin('bus'), COL.red, { op: .4 + .6 * P.get('rt.rhyBus') });
        if (P.get('rt.rhygran')) cable(jout('rhy'), jin('e2'), COL.grey, { sag: 60 });
        cable(jout('bus'), jin('fx'), COL.red, { sag: 30 });
        cable(jout('fx'), jin('out'), COL.black, { sag: 90 });
        // feedback matrica
        E.forEach((s, i) => E.forEach((d, j) => {
          const v = P.get(`fb.${i}.${j}`) || 0; if (Math.abs(v) < .02) return;
          cable(fbo(s), fbi(d), v > 0 ? COL.red : COL.black, { w: 2 + Math.abs(v) * 4, op: .45 + Math.abs(v) * .55, loop: i === j, sag: 50 + Math.abs(i - j) * 20 });
        }));
        // FX slot nazivi
        root.querySelectorAll('[data-slot]').forEach(t => { const i = +t.dataset.slot, ty = P.get(`fx.${i}.type`) || 0;
          t.textContent = `${i + 1} ${(MF.FX_REGISTRY[ty] || {}).name || ''}${P.get(`fx.${i}.bypass`) ? '  [BYP]' : ''}`; });
      }
      MF.Params.onAny(id => { if (/^(fb\.|rt\.|fx\.\d\.(type|bypass))/.test(id)) render(); });
      setTimeout(render, 0);
      return root;
    }
  };
})();
