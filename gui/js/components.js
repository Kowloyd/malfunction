/* =====================================================================
   MALFUNCTION GUI — KOMPONENTE
   Svaka komponenta: (paramId, opcije) → DOM element, dvosmjerno vezan.
   ===================================================================== */
(() => {
  const { el, svg, Params: P, Bridge } = MF;
  const C = MF.C = {};

  /* --- Hint (vrijednost pri pomjeranju) ----------------------------- */
  const hint = () => document.getElementById('hint');
  function showHint(e, text) { const h = hint(); if (!h) return; h.textContent = text; h.style.display = 'block'; h.style.left = (e.clientX + 14) + 'px'; h.style.top = (e.clientY - 26) + 'px'; }
  function hideHint() { const h = hint(); if (h) h.style.display = 'none'; }

  /* --- Ugao: -135° … +135° ---------------------------------------- */
  const A0 = -135, A1 = 135;
  const pol = (c, r, deg) => { const a = (deg - 90) * Math.PI / 180; return [c + r * Math.cos(a), c + r * Math.sin(a)]; };
  function arcPath(c, r, d0, d1) {
    if (Math.abs(d1 - d0) < .01) d1 = d0 + .01;
    const [x0, y0] = pol(c, r, Math.min(d0, d1)), [x1, y1] = pol(c, r, Math.max(d0, d1));
    return `M${x0} ${y0} A${r} ${r} 0 ${Math.abs(d1 - d0) > 180 ? 1 : 0} 1 ${x1} ${y1}`;
  }

  /* =================================================================
     KNOB
     opts: { label, size, red, plain, noScale, led:'paramId', short }
     ================================================================= */
  C.Knob = function Knob(id, o = {}) {
    const d = P.def(id, o.param || {});
    const s = o.size || 40, W = s + 20, c = W / 2;
    const root = el('div', 'knob' + (o.red ? ' red' : '') + (o.plain ? ' plain' : '') + (o.cls ? ' ' + o.cls : ''), { style: { '--s': s + 'px' } });
    const well = el('div', 'well');
    const ptr = el('div', 'ptr');
    let arc;
    if (!o.noScale) {
      const g = svg('svg', { class: 'scale', viewBox: `0 0 ${W} ${W}` });
      const n = d.choices ? d.choices.length : 11;
      for (let i = 0; i < n; i++) {
        const a = A0 + (A1 - A0) * i / (n - 1);
        const [x0, y0] = pol(c, s / 2 + 3, a), [x1, y1] = pol(c, s / 2 + (i % 5 === 0 || d.choices ? 8 : 6), a);
        g.append(svg('line', { x1: x0, y1: y0, x2: x1, y2: y1, stroke: '#2a2f33', 'stroke-width': 1.1, 'stroke-linecap': 'round' }));
      }
      arc = svg('path', { fill: 'none', stroke: '#b3261e', 'stroke-width': 2, 'stroke-linecap': 'round', opacity: .85 });
      g.append(arc);
      well.append(g);
    }
    well.append(el('div', 'kb', null, [el('div', 'cap'), ptr]));
    const kids = [];
    if (o.led) kids.push(C.Led(o.led));
    kids.push(well);
    if (o.label) kids.push(el('div', 'lbl small', { text: o.label }));
    const val = el('div', 'val');
    if (!o.noVal) kids.push(val);
    root.append(...kids);

    const bip = d.min < 0 && d.max > 0;
    function draw(v) {
      const n = P.norm(id, v), a = A0 + (A1 - A0) * n;
      ptr.style.setProperty('--a', a + 'deg');
      if (arc) arc.setAttribute('d', bip ? arcPath(c, s / 2 + 4.5, 0, a) : arcPath(c, s / 2 + 4.5, A0, a));
      val.textContent = P.format(id, v);
    }
    P.on(id, draw); draw(P.get(id));

    let y0, n0, drag = false;
    well.addEventListener('pointerdown', e => {
      e.preventDefault(); well.setPointerCapture(e.pointerId); drag = true;
      y0 = e.clientY; n0 = P.norm(id); root.classList.add('active'); Bridge.gesture(id, true);
      showHint(e, (o.label || id) + '  ' + P.format(id));
    });
    well.addEventListener('pointermove', e => {
      if (!drag) return;
      const k = e.shiftKey ? 900 : 220;
      P.set(id, P.fromNorm(id, n0 + (y0 - e.clientY) / k));
      showHint(e, (o.label || id) + '  ' + P.format(id));
    });
    const end = () => { if (!drag) return; drag = false; root.classList.remove('active'); Bridge.gesture(id, false); hideHint(); };
    well.addEventListener('pointerup', end); well.addEventListener('pointercancel', end);
    well.addEventListener('wheel', e => { e.preventDefault(); const st = d.step ? (d.step / (d.max - d.min)) : (e.shiftKey ? .004 : .02);
      P.set(id, P.fromNorm(id, P.norm(id) + (e.deltaY < 0 ? st : -st))); showHint(e, (o.label || id) + '  ' + P.format(id)); clearTimeout(well._t); well._t = setTimeout(hideHint, 700); }, { passive: false });
    well.addEventListener('dblclick', () => P.reset(id));
    well.title = (o.label || id) + ' — povuci gore/dolje · Shift = fino · dupli klik = default';
    return root;
  };

  /* =================================================================
     MACRO — veliki knob sa bjelokosnom skalom 0–10 (TESLA brojčanik)
     ================================================================= */
  C.Macro = function Macro(id, name, o = {}) {
    P.def(id, { def: 0, unit: '%', label: name });
    const S = o.size || 132, c = S / 2, k = S / 132;
    const g = svg('svg', { viewBox: `0 0 ${S} ${S}`, width: S, height: S });
    g.append(svg('circle', { cx: c, cy: c, r: 61 * k, fill: 'none', stroke: '#1d1f21', 'stroke-width': .8 }));
    for (let i = 0; i <= 50; i++) {
      const a = A0 + (A1 - A0) * i / 50, big = i % 5 === 0;
      const [x0, y0] = pol(c, 61 * k, a), [x1, y1] = pol(c, (big ? 54 : 57.5) * k, a);
      g.append(svg('line', { x1: x0, y1: y0, x2: x1, y2: y1, stroke: i > 40 ? '#b3261e' : '#1d1f21', 'stroke-width': big ? 1.2 : .6 }));
      if (big) { const [tx, ty] = pol(c, 47 * k, a);
        const t = svg('text', { x: tx, y: ty + 3 * k, 'text-anchor': 'middle', 'font-size': Math.max(6.5, 8.5 * k), 'font-family': 'var(--font-label)', fill: i > 40 ? '#b3261e' : '#1d1f21', 'font-weight': 700 }); t.textContent = i / 5; g.append(t); }
    }
    g.append(svg('path', { d: arcPath(c, 63.5 * k, A0 + (A1 - A0) * .8, A1), fill: 'none', stroke: '#b3261e', 'stroke-width': 2.4 * k }));
    const dial = el('div', 'dial', { style: { width: S + 'px', height: S + 'px' } }, [g, C.Knob(id, { size: Math.round(58 * k), noScale: true, red: true, label: null, noVal: true })]);
    const read = el('div', 'read');
    P.on(id, v => read.textContent = (v * 10).toFixed(1)); read.textContent = (P.get(id) * 10).toFixed(1);
    const nm = el('div', 'name', { text: name, style: o.size ? { fontSize: '10px', letterSpacing: '2px' } : null });
    if (o.inlineRead) { nm.append(el('span', 'read', { text: '', style: { marginLeft: '6px' } })); const r2 = nm.lastChild; P.on(id, v => r2.textContent = (v * 10).toFixed(1)); r2.textContent = (P.get(id) * 10).toFixed(1); }
    return el('div', 'macro', null, o.inlineRead ? [dial, nm] : [dial, nm, read]);
  };

  /* LED bar (gain reduction / nivo) */
  C.LedBar = function LedBar(n = 10, o = {}) {
    const segs = Array.from({ length: n }, (_, i) => el('i', i >= n * .7 ? 'r' : i >= n * .4 ? 'a' : ''));
    const b = el('div', 'ledbar', null, segs);
    return { el: b, set(v) { const k = Math.round(Math.max(0, Math.min(1, v)) * n); segs.forEach((s, i) => s.classList.toggle('on', i < k)); } };
  };

  /* =================================================================
     LED (klikabilni enable)
     ================================================================= */
  C.Led = function Led(id, color = '') {
    P.def(id, { bool: true, def: 1 });
    const b = el('div', 'push ' + color, { style: { gap: 0 } }, el('div', 'led'));
    const draw = v => b.classList.toggle('on', !!v); P.on(id, draw); draw(P.get(id));
    b.addEventListener('click', () => P.set(id, P.get(id) ? 0 : 1));
    b.title = 'Uključi / isključi';
    return b;
  };

  /* =================================================================
     TOGGLE — metalna poluga (2 pozicije)
     ================================================================= */
  C.Toggle = function Toggle(id, top, bottom, o = {}) {
    P.def(id, { bool: true, def: o.def || 0 });
    const root = el('div', 'toggle', null, [el('div', 't-lab', { text: top }), el('div', 'nut', null, el('div', 'lever')), el('div', 't-lab', { text: bottom })]);
    if (o.label) root.append(el('div', 'lbl small', { text: o.label, style: { marginTop: '2px' } }));
    const draw = v => root.classList.toggle('on', !!v); P.on(id, draw); draw(P.get(id));
    root.addEventListener('click', () => P.set(id, P.get(id) ? 0 : 1));
    return root;
  };

  /* =================================================================
     PUSH — HAMEG taster sa LED-om
     ================================================================= */
  C.Push = function Push(id, label, o = {}) {
    const root = el('div', 'push ' + (o.color || '') + (o.dark ? ' darkkey' : ''));
    if (o.led !== false) root.append(el('div', 'led'));
    root.append(el('div', 'key', { text: label, style: o.w ? { minWidth: o.w + 'px' } : null }));
    if (o.sub) root.append(el('div', 'p-lab', { text: o.sub }));
    if (id) {
      P.def(id, { bool: true, def: o.def || 0 });
      const draw = v => root.classList.toggle('on', !!v); P.on(id, draw); draw(P.get(id));
      root.addEventListener('click', () => P.set(id, P.get(id) ? 0 : 1));
    } else if (o.onClick) {
      root.addEventListener('click', e => { root.classList.add('on'); setTimeout(() => root.classList.remove('on'), 160); o.onClick(e); });
    }
    return root;
  };

  /* =================================================================
     SEG — radio grupa tastera za choice parametar
     ================================================================= */
  C.Seg = function Seg(id, choices, o = {}) {
    P.def(id, { choices, def: o.def || 0, label: o.label });
    const row = el('div', 'seg');
    const btns = choices.map((ch, i) => {
      const b = el('div', 'push ' + (o.color || 'amber') + (o.dark ? ' darkkey' : ''), null, [o.led === false ? null : el('div', 'led'), el('div', 'key', { text: ch, style: o.w ? { minWidth: o.w + 'px' } : null })]);
      b.addEventListener('click', () => P.set(id, i));
      row.append(b); return b;
    });
    const draw = v => btns.forEach((b, i) => b.classList.toggle('on', i === v)); P.on(id, draw); draw(P.get(id));
    if (!o.label) return row;
    return el('div', 'seg-wrap', null, [el('div', 'lbl small', { text: o.label }), row]);
  };

  /* =================================================================
     SELECT — CRT padajući izbor
     ================================================================= */
  C.Select = function Select(id, choices, o = {}) {
    P.def(id, { choices, def: o.def || 0 });
    const s = el('select', 'sel', { style: o.w ? { width: o.w + 'px' } : null });
    choices.forEach((c, i) => s.append(el('option', null, { value: i, text: c })));
    const draw = v => { s.value = v; }; P.on(id, draw); draw(P.get(id));
    s.addEventListener('change', () => P.set(id, +s.value));
    return s;
  };

  /* =================================================================
     FADER — horizontalni (unipolarni / bipolarni)
     ================================================================= */
  C.Fader = function Fader(id, o = {}) {
    const d = P.def(id, o.param || { min: -1, max: 1, def: 0, unit: 'bi' });
    const fill = el('div', 'fill'), t = el('div', 't');
    const f = el('div', 'fader', { style: { width: (o.w || 110) + 'px' } }, [d.min < 0 ? el('div', 'zero') : null, fill, t]);
    const draw = v => { const n = P.norm(id, v);
      if (d.min < 0) { const z = P.norm(id, 0); fill.style.left = Math.min(n, z) * 100 + '%'; fill.style.width = Math.abs(n - z) * 100 + '%'; }
      else { fill.style.left = '0'; fill.style.width = n * 100 + '%'; }
      t.textContent = P.format(id, v); };
    P.on(id, draw); draw(P.get(id));
    let drag = false;
    const at = e => { const r = f.getBoundingClientRect(); P.set(id, P.fromNorm(id, (e.clientX - r.left) / r.width)); };
    f.addEventListener('pointerdown', e => { drag = true; f.setPointerCapture(e.pointerId); Bridge.gesture(id, true); at(e); });
    f.addEventListener('pointermove', e => drag && at(e));
    f.addEventListener('pointerup', () => { drag = false; Bridge.gesture(id, false); });
    f.addEventListener('dblclick', () => P.reset(id));
    return f;
  };

  /* =================================================================
     METER — analogni VU instrument (bjelokost, crvena zona, igla)
     ================================================================= */
  C.Meter = function Meter(o = {}) {
    const w = o.w || 170, h = o.h || 92, cx = w / 2, cy = h + 28, R = h + 6;
    const g = svg('svg', { width: w, height: h, viewBox: `0 0 ${w} ${h}` });
    const marks = o.marks || [[-20, 0], [-10, .2], [-7, .32], [-5, .42], [-3, .55], [-2, .62], [-1, .7], [0, .78], [1, .86], [2, .93], [3, 1]];
    const span = 50;
    const ang = n => -span + 2 * span * n;
    for (let i = 0; i <= 40; i++) {
      const n = i / 40, a = ang(n), [x0, y0] = pol(cx, cy, R - 16, a), [x1, y1] = [cx + (R - 12) * Math.sin(a * Math.PI / 180), cy - (R - 12) * Math.cos(a * Math.PI / 180)];
      g.append(svg('line', { x1: cx + (R - 16) * Math.sin(a * Math.PI / 180), y1: cy - (R - 16) * Math.cos(a * Math.PI / 180), x2: x1, y2: y1, stroke: n > .78 ? '#b3261e' : '#1d1f21', 'stroke-width': .6 }));
    }
    marks.forEach(([db, n]) => {
      const a = ang(n) * Math.PI / 180;
      g.append(svg('line', { x1: cx + (R - 16) * Math.sin(a), y1: cy - (R - 16) * Math.cos(a), x2: cx + (R - 8) * Math.sin(a), y2: cy - (R - 8) * Math.cos(a), stroke: n > .78 ? '#b3261e' : '#1d1f21', 'stroke-width': 1.2 }));
      const t = svg('text', { x: cx + (R - 2) * Math.sin(a), y: cy - (R - 2) * Math.cos(a) + 3, 'text-anchor': 'middle', 'font-size': 7.5, 'font-family': 'var(--font-label)', 'font-weight': 700, fill: n > .78 ? '#b3261e' : '#1d1f21' });
      t.textContent = o.labels ? '' : Math.abs(db); g.append(t);
    });
    g.append(svg('path', { d: `M${cx + (R - 18) * Math.sin(ang(.78) * Math.PI / 180)} ${cy - (R - 18) * Math.cos(ang(.78) * Math.PI / 180)} A${R - 18} ${R - 18} 0 0 1 ${cx + (R - 18) * Math.sin(span * Math.PI / 180)} ${cy - (R - 18) * Math.cos(span * Math.PI / 180)}`, stroke: '#b3261e', 'stroke-width': 3, fill: 'none' }));
    const tl = svg('text', { x: cx, y: h - 26, 'text-anchor': 'middle', 'font-size': 13, 'font-family': 'var(--font-label)', 'font-weight': 700, fill: '#b3261e' }); tl.textContent = o.title || 'VU'; g.append(tl);
    const st = svg('text', { x: cx, y: h - 14, 'text-anchor': 'middle', 'font-size': 6.5, 'font-family': 'var(--font-label)', 'letter-spacing': 1.5, fill: '#1d1f21' }); st.textContent = o.sub || 'MALFUNCTION · 0 VU = +4 dBu'; g.append(st);
    const needle = svg('line', { x1: cx, y1: cy, x2: cx, y2: cy - R + 6, stroke: '#111', 'stroke-width': 1.3, 'stroke-linecap': 'round' });
    g.append(needle);
    g.append(svg('rect', { x: 0, y: h - 9, width: w, height: 9, fill: '#2d2829' }));
    let cur = 0, target = 0;
    const m = { el: el('div', 'meter', null, g), set(v) { target = Math.max(0, Math.min(1.05, v)); },
      tick() { cur += (target - cur) * (target > cur ? .28 : .09); needle.setAttribute('transform', `rotate(${ang(cur)} ${cx} ${cy})`); } };
    MF.meters.push(m); return m;
  };
  MF.meters = [];

  /* =================================================================
     MODULE — sekcija sa graviranom pločicom
     ================================================================= */
  C.Module = function Module(title, num, kids, o = {}) {
    const m = el('div', 'module' + (o.dark ? ' dark' : '') + (o.cls ? ' ' + o.cls : ''), { style: o.style || null });
    m.append(el('div', 'plate', null, [num ? el('span', 'num', { text: num }) : null, el('span', null, { text: title })]));
    if (o.tag) m.append(el('div', 'tag', { text: o.tag }));
    if (o.head) { const h = el('div', 'head', null, o.head); h.querySelectorAll('.led').forEach(l => l.remove()); m.append(h); }
    m.append(...(Array.isArray(kids) ? kids : [kids]));
    return m;
  };

  /* Kratice za layout */
  C.row = (kids, o = {}) => el('div', 'row' + (o.cls ? ' ' + o.cls : ''), { style: o.style || null }, kids);
  C.col = (kids, o = {}) => el('div', 'col' + (o.cls ? ' ' + o.cls : ''), { style: o.style || null }, kids);
  C.lbl = (t, cls = '') => el('div', 'lbl ' + cls, { text: t });
  C.sep = () => el('div', 'sep');
  C.hsep = () => el('div', 'hsep');
  C.grid = (kids, cols, gap = 6, style = {}) => el('div', null, { style: Object.assign({ display: 'grid', gridTemplateColumns: `repeat(${cols}, minmax(0, 1fr))`, gap: gap + 'px', justifyItems: 'center', alignItems: 'start' }, style) }, kids);

  /* CRT canvas sa automatskim DPR skaliranjem */
  C.Crt = function Crt(w, h, drawFn, o = {}) {
    const cv = el('canvas', null, { width: w * 2, height: h * 2 });
    const crt = el('div', 'crt', { style: { width: w + 'px', height: h + 'px' } }, cv);
    const ctx = cv.getContext('2d'); ctx.scale(2, 2);
    MF.scopes.push({ crt, draw: t => { if (crt.offsetParent) drawFn(ctx, w, h, t); } });
    return o.bezel ? el('div', 'bezel', null, crt) : crt;
  };
  MF.scopes = [];

  /* CRT mreža (HAMEG 10×8) */
  C.grid8 = function (ctx, w, h, nx = 10, ny = 8) {
    ctx.clearRect(0, 0, w, h);
    ctx.strokeStyle = 'rgba(120,210,185,.18)'; ctx.lineWidth = 1;
    ctx.beginPath();
    for (let i = 1; i < nx; i++) { const x = Math.round(w * i / nx) + .5; ctx.moveTo(x, 0); ctx.lineTo(x, h); }
    for (let j = 1; j < ny; j++) { const y = Math.round(h * j / ny) + .5; ctx.moveTo(0, y); ctx.lineTo(w, y); }
    ctx.stroke();
    ctx.strokeStyle = 'rgba(120,210,185,.32)'; ctx.beginPath();
    ctx.moveTo(w / 2 + .5, 0); ctx.lineTo(w / 2 + .5, h); ctx.moveTo(0, h / 2 + .5); ctx.lineTo(w, h / 2 + .5);
    for (let i = 0; i < nx * 5; i++) { const x = w * i / (nx * 5); ctx.moveTo(x, h / 2 - 2); ctx.lineTo(x, h / 2 + 3); }
    ctx.stroke();
  };
  C.trace = function (ctx, pts, glow = 1) {
    ctx.lineJoin = 'round';
    ctx.strokeStyle = 'rgba(143,247,201,.18)'; ctx.lineWidth = 6 * glow; stroke();
    ctx.strokeStyle = 'rgba(143,247,201,.45)'; ctx.lineWidth = 2.6; stroke();
    ctx.strokeStyle = '#d9ffee'; ctx.lineWidth = 1.1; stroke();
    function stroke() { ctx.beginPath(); pts.forEach(([x, y], i) => i ? ctx.lineTo(x, y) : ctx.moveTo(x, y)); ctx.stroke(); }
  };
})();
