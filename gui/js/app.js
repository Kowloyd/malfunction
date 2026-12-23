/* =====================================================================
   MALFUNCTION GUI — APP SHELL
   7U rack okvir · navigacija · ZOOM 50–150 % · animacija · preview sim
   ===================================================================== */
(() => {
  const { el, Params: P, Bridge, C } = MF;
  const BASE_W = 1396, BASE_H = 900;
  const PAGES = ['MAIN', 'ENGINES', 'RHYTHM', 'MODULATION', 'ROUTING', 'EFFECTS', 'ADVANCED'];
  const ZMIN = .5, ZMAX = 1.5;

  const App = MF.App = {};

  function ear(side) {
    const e = el('div', 'ear tex-brushed ' + side);
    // 7U = 21 rupa; standardni raspored slotova po U (pozicije 1., 3. rupa u svakom U)
    [0.5, 2.5, 4.5, 6.5].forEach((u, i) => { const s = el('div', 'slot', { style: { top: `calc(${(u / 7) * 100}% - 5px)` } }, el('i', null, { style: { '--r': (i * 37 + (side === 'left' ? 10 : 55)) + 'deg' } })); e.append(s); });
    e.append(el('div', 'handle'));
    return e;
  }

  App.build = function () {
    const stage = el('div', null, { id: 'stage' });
    const rack = el('div', null, { id: 'rack' });
    const face = el('div', 'faceplate tex-brushed');

    /* header */
    const pageBtns = PAGES.map((p, i) => { const b = el('div', 'pagebtn', { onclick: () => App.show(i) }, [el('div', 'lamp'), el('div', 'cap', { text: p })]); return b; });
    P.def('power', { bool: true, def: 1 });
    const pilot = el('div', 'pilot');
    P.on('power', v => pilot.classList.toggle('off', !v));
    const header = el('div', 'header tex-hammer', null, [
      el('div', 'brand', null, [el('div', 'logo', { html: 'MALFUNCTI<b>O</b>N' }), el('div', 'sub', { text: 'HYBRID NONLINEAR EXPERIMENTAL SYNTH · MF-7' })]),
      el('div', 'pages', null, pageBtns),
      el('div', 'power', null, [pilot, C.Toggle('power', 'I', '0', { def: 1 })])
    ]);
    header.querySelectorAll('.toggle .t-lab').forEach(l => l.style.color = '#e8eeee');

    /* body */
    const body = el('div', 'body');
    const pages = PAGES.map(p => MF.Pages[p]());
    body.append(...pages);

    /* footer */
    const lamps = MF.STATES.map((s, i) => { const l = el('div', 'statelamp' + (i === 3 ? ' crit' : i === 0 ? ' ok' : ''), null, [el('i'), el('span', null, { text: s })]);
      P.on('state.current', v => l.classList.toggle('on', v === i)); l.classList.toggle('on', i === 0); return l; });
    const cpuLcd = el('div', 'lcd', { text: 'CPU 00%' }), voiceLcd = el('div', 'lcd', { text: 'VOICES 00/32' }), bridgeLcd = el('div', 'lcd', { text: 'LINK ' + Bridge.mode });
    const zr = el('div', 'zr'), zrange = el('input', null, { type: 'range', min: ZMIN * 100, max: ZMAX * 100, step: 5 });
    const zbtns = [50, 75, 100, 125, 150].map(z => el('div', 'z', { text: z + '%', onclick: () => App.zoom(z / 100) }));
    zrange.addEventListener('input', () => App.zoom(zrange.value / 100));
    const footer = el('div', 'footer tex-hammer', null, [
      el('div', 'row center', { style: { gap: '16px' } }, lamps), el('div', 'sep', { style: { background: 'rgba(0,0,0,.5)', boxShadow: '1px 0 0 rgba(255,255,255,.15)' } }),
      cpuLcd, voiceLcd, bridgeLcd,
      el('div', 'zoom', null, [el('span', null, { text: 'ZOOM' }), ...zbtns, zrange, zr, el('div', 'z', { text: 'FIT', onclick: () => App.fit() })])
    ]);
    App._z = { zr, zrange, zbtns, cpuLcd, voiceLcd };

    face.append(header, body, footer);
    [[8, 8], [8, -1], [-1, 8], [-1, -1]].forEach(([l, t], i) => face.append(el('div', 'screw', { style: { [l < 0 ? 'right' : 'left']: '10px', [t < 0 ? 'bottom' : 'top']: '10px', '--r': (i * 47) + 'deg', zIndex: 3 } })));
    rack.append(ear('left'), face, ear('right'));
    stage.append(rack);
    document.body.append(stage, el('div', null, { id: 'hint' }));
    App.stage = stage; App.rack = rack; App.pageEls = pages; App.pageBtns = pageBtns;
  };

  App.show = function (i) {
    App.pageEls.forEach((p, j) => p.classList.toggle('on', i === j));
    App.pageBtns.forEach((b, j) => b.classList.toggle('on', i === j));
    MF.store.set('page', i);
  };

  /* fromHost = true: veličinu je već postavio host (plugin prozor) → ne šalji resize nazad */
  App.zoom = function (z, fromHost) {
    z = Math.round(Math.min(ZMAX, Math.max(ZMIN, z)) * 100) / 100;
    App.z = z;
    App.rack.style.transform = `scale(${z})`;
    App.stage.style.width = BASE_W * z + 'px'; App.stage.style.height = BASE_H * z + 'px';
    App.stage.style.setProperty('--stage-h', BASE_H * z + 'px'); App.stage.classList.add('centered');
    const { zr, zrange, zbtns } = App._z;
    zr.textContent = Math.round(z * 100) + '%'; zrange.value = z * 100;
    zbtns.forEach(b => b.classList.toggle('on', parseInt(b.textContent) === Math.round(z * 100)));
    if (!App.hosted) MF.store.set('zoom', z);
    if (!fromHost) Bridge.send({ type: 'resize', zoom: z, width: Math.round(BASE_W * z), height: Math.round(BASE_H * z) });
  };
  App.fit = () => App.hosted ? null : App.zoom(Math.floor(Math.min(innerWidth / BASE_W, innerHeight / BASE_H) * 20) / 20);

  App.exportState = function () {
    const blob = new Blob([JSON.stringify({ params: P.snapshot(), seq: MF.Seq.data }, null, 1)], { type: 'application/json' });
    const a = el('a', null, { href: URL.createObjectURL(blob), download: 'malfunction-state.json' }); a.click();
  };

  /* ---------------- animacija + preview simulacija ----------------- */
  let last = 0, stepClock = 0, step = -1;
  Bridge.on('meter', m => { if (MF.vu) { MF.vu[0].set(m.l); MF.vu[1].set(m.r); } if (MF.fbMeter && m.fb != null) MF.fbMeter.set(m.fb); if (MF.grBar && m.gr != null) MF.grBar.set(m.gr); });
  Bridge.on('toast', m => MF.toast(m.text));
  Bridge.on('learned', m => MF.toast(`CC ${m.cc} → ${m.id.toUpperCase()}`));
  Bridge.on('transport', m => { step = m.step; MF.seqPlayhead && MF.seqPlayhead(step); });
  Bridge.on('zoom', m => App.zoom(m.zoom, true));
  Bridge.on('cpu', m => { App._z.cpuLcd.textContent = 'CPU ' + String(Math.round(m.cpu)).padStart(2, '0') + '%'; App._z.voiceLcd.textContent = `VOICES ${String(m.voices).padStart(2, '0')}/32`;
    MF.cpuMeters && (MF.cpuMeters[0].set(m.cpu / 100), MF.cpuMeters[1].set((m.ram || 0) / 600)); });

  function frame(t) {
    const dt = t - last; last = t;
    MF.scopes.forEach(s => s.draw(t));
    if (Bridge.mode === 'PREVIEW' && P.get('power')) {
      const a = MF.amount(), lvl = Math.pow(10, (P.get('master.level') || 0) / 20);
      const n = () => Math.random() * .06;
      MF.vu && (MF.vu[0].set((.55 + a.fb * .2 + a.chaos * .15 + n() + Math.sin(t / 700) * .05) * lvl), MF.vu[1].set((.53 + a.fb * .2 + a.chaos * .18 + n() + Math.cos(t / 650) * .05) * lvl));
      MF.fbMeter && MF.fbMeter.set(P.get('e4.amount') * .9 + n() * a.instab);
      MF.rackMeters && MF.rackMeters.forEach((m, i) => m.set(.5 + n() + i * .05));
      if (MF.grBar && Math.floor(t / 60) !== Math.floor((t - dt) / 60)) {
        const thr = P.get('mfx.comp.thr'), ratio = P.get('mfx.comp.ratio');
        MF.grBar.set(P.get('mfx.comp.on') ? Math.max(0, (-thr - 2) / 46) * (1 - 1 / ratio) * 1.6 * (.75 + Math.random() * .25) : 0);
      }
      const cpu = 18 + P.get('perf.profile') * 14 + a.frag * 10 + Math.random() * 3;
      MF.cpuMeters && (MF.cpuMeters[0].set(cpu / 100), MF.cpuMeters[1].set(.45 + P.get('perf.profile') * .12));
      if (Math.floor(t / 500) !== Math.floor((t - dt) / 500)) { App._z.cpuLcd.textContent = 'CPU ' + String(Math.round(cpu)).padStart(2, '0') + '%';
        App._z.voiceLcd.textContent = `VOICES ${String(Math.min(P.get('voice.poly'), 4 + Math.floor(Math.random() * 3))).padStart(2, '0')}/32`; }
      if (P.get('seq.run')) {
        const bpm = 128, res = [2, 4, 8, 6][P.get('seq.res')], stepMs = 60000 / bpm / res;
        stepClock += dt; if (stepClock >= stepMs) { stepClock %= stepMs; step = (step + 1) % MF.Seq.len(); MF.seqPlayhead(step);
          const pg = Math.floor(step / 16); if (pg !== P.get('seq.page') && P.get('seq.follow') !== 0) P.set('seq.page', pg); }
      } else if (step !== -1) { step = -1; MF.seqPlayhead(-1); }
    }
    MF.meters.forEach(m => m.tick());
    requestAnimationFrame(frame);
  }

  App.start = function () {
    App.build();
    MF.Seq.generate();
    App.show(MF.store.get('page', 0));
    App.hosted = Bridge.mode !== 'PREVIEW';
    document.body.classList.toggle('hosted', App.hosted);
    if (App.hosted) App.zoom(Math.min(ZMAX, Math.max(ZMIN, innerWidth / BASE_W)), true);   // tačna vrijednost stiže od hosta
    else App.zoom(MF.store.get('zoom', 1));
    if (MF.sysLcd) MF.sysLcd.innerHTML = `LINK · ${Bridge.mode}<br>PARAMS · ${P.list().length}<br>UI BASE · ${BASE_W}×${BASE_H} (7U)<br>ZOOM · ${ZMIN * 100}–${ZMAX * 100}%`;
    addEventListener('keydown', e => {
      if (e.target.tagName === 'INPUT') return;
      if ((e.ctrlKey || e.metaKey) && (e.key === '=' || e.key === '+')) { e.preventDefault(); App.zoom(App.z + .05); }
      else if ((e.ctrlKey || e.metaKey) && e.key === '-') { e.preventDefault(); App.zoom(App.z - .05); }
      else if ((e.ctrlKey || e.metaKey) && e.key === '0') { e.preventDefault(); App.zoom(1); }
      else if (!e.ctrlKey && !e.metaKey && e.key >= '1' && e.key <= '7') App.show(+e.key - 1);
    });
    Bridge.send({ type: 'ready', params: P.list().map(d => ({ id: d.id, min: d.min, max: d.max, def: d.def, step: d.step, choices: d.choices })) });
    requestAnimationFrame(frame);
  };
  document.readyState === 'loading' ? document.addEventListener('DOMContentLoaded', App.start) : App.start();
})();

/* ---------------- toast + preset kontekstni meni ------------------- */
MF.toast = (() => {
  let t = null, box = null;
  return text => {
    if (!box) { box = MF.el('div', 'mf-toast'); document.body.append(box); }
    box.textContent = text; box.classList.add('on');
    clearTimeout(t); t = setTimeout(() => box.classList.remove('on'), 1800);
  };
})();

MF.presetMenu = function (e, p, refresh) {
  const { el, Bridge } = MF;
  document.querySelectorAll('.mf-menu').forEach(m => m.remove());
  const act = (name, extra) => () => { Bridge.send(Object.assign({ type: 'action', name, preset: p.i }, extra || {})); close(); };
  const user = p.bank === 1, empty = user && /EMPTY/.test(p.name);
  const items = [
    ['LOAD', act('load'), !empty],
    ['SAVE OVDJE', act('save'), user],
    ['SAVE AS NEW', () => { close(); ask('IME PRESETA', p.name, v => Bridge.send({ type: 'action', name: 'saveAs', label: v })); }, true],
    ['RENAME', () => { close(); ask('NOVO IME', p.name, v => Bridge.send({ type: 'action', name: 'rename', preset: p.i, label: v })); }, user && !empty],
    ['DUPLICATE', act('duplicate'), !empty],
    ['DELETE', act('delete'), user && !empty],
    ['EXPORT…', act('export'), !empty],
    ['IMPORT…', act('import'), true]
  ];
  const menu = el('div', 'mf-menu', { style: { left: e.clientX + 'px', top: e.clientY + 'px' } },
    items.filter(i => i[2]).map(([t, f]) => el('div', 'mi', { text: t, onclick: f })));
  function close() { menu.remove(); document.removeEventListener('mousedown', outside, true); }
  function outside(ev) { if (!menu.contains(ev.target)) close(); }
  document.body.append(menu);
  setTimeout(() => document.addEventListener('mousedown', outside, true));
  function ask(title, def, done) {
    const inp = el('input', null, { value: def.replace(/ \*$/, ''), maxlength: 40 });
    const box = el('div', 'mf-modal', null, [el('div', 't', { text: title }), inp,
      el('div', 'b', null, [el('span', 'mi', { text: 'OK', onclick: () => { box.remove(); inp.value.trim() && done(inp.value.trim().toUpperCase()); } }),
                            el('span', 'mi', { text: 'CANCEL', onclick: () => box.remove() })])]);
    inp.addEventListener('keydown', ev => { if (ev.key === 'Enter') box.querySelector('.mi').click(); if (ev.key === 'Escape') box.remove(); });
    document.body.append(box); inp.focus(); inp.select();
  }
};
