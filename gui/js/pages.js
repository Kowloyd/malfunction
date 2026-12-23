/* =====================================================================
   MALFUNCTION GUI — STRANICE
   MAIN · ENGINES · RHYTHM · MODULATION · ROUTING · EFFECTS · ADVANCED
   Svaka stranica je funkcija koja vraća DOM; nema globalnog stanja
   osim MF.Params i MF.Seq.
   ===================================================================== */
(() => {
  const { el, Params: P, Bridge, C } = MF;
  const K = C.Knob, Mod = C.Module, row = C.row, col = C.col;
  const Pages = MF.Pages = {};

  /* ---------------- zajedničke liste ------------------------------- */
  const WAVES = ['SAW', 'SQR', 'TRI', 'SIN', 'PLS'];
  const STATES = ['NORMAL', 'UNSTABLE', 'DEGRADING', 'COLLAPSE', 'RECOVERY'];
  MF.STATES = STATES;
  const MOD_SRC = ['— OFF —', 'LFO 1', 'LFO 2', 'LFO 3', 'LFO 4', 'RND 1', 'RND 2', 'RND 3', 'RND 4', 'DRIFT 1', 'DRIFT 2', 'PROB 1', 'PROB 2',
    'ENV 1', 'ENV 2', 'ENV 3', 'ENV 4', 'VELOCITY', 'AFTERTOUCH', 'MPE X', 'MPE Y', 'MPE Z', 'MOD WHEEL', 'KEY TRACK', 'CHAOS GEN', 'RHY GATE', 'RHY ACCENT', 'RHY VELOCITY', 'RHY STEP'];
  const MOD_DST = ['— OFF —', 'E1 PITCH', 'E1 DETUNE', 'E1 PWM', 'E1 DRIFT', 'FILTER CUTOFF', 'FILTER RESO', 'FILTER DRIVE', 'GRAIN SIZE', 'GRAIN DENSITY', 'GRAIN POS', 'GRAIN SCATTER',
    'CORRUPT BITS', 'CORRUPT RATE', 'CORRUPT DROPOUT', 'SPECTRAL SMEAR', 'FREQ SHIFT', 'FB AMOUNT', 'FB COLOR', 'FB DELAY', 'CHAOS RATE', 'MACRO INSTAB', 'MACRO DESTR', 'MACRO FRAG',
    'MACRO CHAOS', 'MACRO FB', 'MACRO DECAY', 'FX SLOT 1 MIX', 'FX SLOT 2 MIX', 'MASTER LEVEL'];

  /* ================================================================
     MAIN
     ================================================================ */
  Pages.MAIN = function () {
    const page = el('div', 'page', { style: { gridTemplateColumns: '232px minmax(0, 1fr)', gap: '12px' } });
    const pct = (d = 0) => ({ def: d, unit: '%' });
    const bi = (d = 0) => ({ min: -1, max: 1, def: d, unit: 'bi' });
    const ks = 30;

    /* ================= LIJEVA KOLONA: kompaktni preset meni + mali scope */
    const pb = MF.Presets;
    const search = el('input', 'inp', { placeholder: 'SEARCH…', style: { width: '100%' } });
    const catSel = el('select', 'sel', { style: { width: '100%' } }, [el('option', null, { value: -1, text: 'ALL CATEGORIES' }), ...pb.cats.map((c, i) => el('option', null, { value: i, text: c }))]);
    const list = el('div', 'plist sm ph');
    const info = el('div', 'lcd', { style: { fontSize: '9.5px', whiteSpace: 'nowrap', overflow: 'hidden', textOverflow: 'ellipsis' } });
    let offset = 0; const ROWS = 11;
    function filtered() {
      const bank = P.get('preset.bank'), q = search.value.trim().toLowerCase(), fav = P.get('preset.favOnly'), cat = +catSel.value;
      return pb.items.filter(p => p.bank === bank && (cat < 0 || p.cat === cat) && (!fav || p.fav) && (!q || p.name.toLowerCase().includes(q)));
    }
    function renderList() {
      const f = filtered(), cur = P.get('preset.index'), ci = f.findIndex(p => p.i === cur);
      if (ci >= 0 && (ci < offset || ci >= offset + ROWS)) offset = Math.max(0, ci - 3);
      offset = Math.max(0, Math.min(offset, f.length - ROWS));
      list.replaceChildren(...f.slice(offset, offset + ROWS).map(p => el('div', 'it' + (p.i === cur ? ' on' : ''), { onclick: () => P.set('preset.index', p.i), ondblclick: () => { p.fav = !p.fav; Bridge.send({ type: 'action', name: 'fav', preset: p.i, fav: p.fav }); renderList(); }, oncontextmenu: e => { e.preventDefault(); MF.presetMenu(e, p, renderList); } },
        [el('span', 'c', { text: String(p.no).padStart(4, '0') }), el('span', null, { text: p.name }), el('span', 'f', { text: p.fav ? '★' : '' })])));
      const p = pb.items[cur]; info.textContent = p ? `${pb.cats[p.cat] || 'USER'} · ${f.length} PRESETS` : '';
    }
    list.addEventListener('wheel', e => { e.preventDefault(); offset += e.deltaY > 0 ? 2 : -2; renderList(); }, { passive: false });
    P.def('preset.index', { min: 0, max: pb.items.length - 1, step: 1, def: 0 });
    P.def('preset.bank', { choices: ['FACTORY', 'USER'] });
    P.def('preset.favOnly', { bool: true });
    ['preset.index', 'preset.bank', 'preset.favOnly'].forEach(id => P.on(id, renderList));
    search.addEventListener('input', () => { offset = 0; renderList(); });
    catSel.addEventListener('change', () => { offset = 0; renderList(); });
    const step = dir => { const f = filtered(); const i = f.findIndex(p => p.i === P.get('preset.index')); const n = f[(i + dir + f.length) % f.length]; if (n) P.set('preset.index', n.i); };
    const action = name => () => Bridge.send({ type: 'action', name, preset: P.get('preset.index') });
    const browser = Mod('PRESETS', '01', [
      row([C.Seg('preset.bank', ['FACTORY', 'USER'], { color: 'amber', dark: true, w: 52 }), el('div', 'grow'), C.Push('preset.favOnly', '★', { dark: true })], { style: { marginBottom: '6px', alignItems: 'flex-end' } }),
      search, el('div', null, { style: { height: '5px' } }), catSel,
      el('div', 'crt', { style: { marginTop: '9px', height: (ROWS * 17 + 10) + 'px', padding: '5px 0' } }, list),
      el('div', null, { style: { height: '9px' } }), info,
      row([C.Push(null, '◀', { dark: true, led: false, onClick: () => step(-1) }), C.Push(null, '▶', { dark: true, led: false, onClick: () => step(1) }), el('div', 'grow'),
        C.Push(null, 'SAVE', { led: false, onClick: action('save') }), C.Push('preset.ab', 'A/B', { color: 'amber', led: false })], { style: { marginTop: '8px', gap: '5px' } })
    ], { dark: true, cls: 'tight', style: { flex: 1 } });
    renderList();

    const scope = el('div', 'bezel', { style: { padding: '7px' } }, C.Crt(180, 72, MF.Scope.main));
    const vuL = C.Meter({ w: 86, h: 52, title: 'L', sub: 'dB' }), vuR = C.Meter({ w: 86, h: 52, title: 'R', sub: 'dB' });
    MF.vu = [vuL, vuR];
    P.def('main.timebase', { min: 1, max: 8, def: 3, step: 1, fmt: v => v + ' CYC' });
    const monitor = Mod('OUTPUT', '02', [
      scope,
      row([vuL.el, vuR.el], { style: { justifyContent: 'space-between', marginTop: '9px' } }),
      C.grid([K('master.level', { label: 'MASTER', size: 28, red: true, param: { min: -60, max: 6, def: 0, unit: 'dB' } }),
        K('out.width', { label: 'WIDTH', size: 24, param: pct(.5) }), K('main.timebase', { label: 'TIME/DIV', size: 24, plain: true })], 3, 0, { marginTop: '6px', alignItems: 'end' })
    ], { cls: 'tight', head: [C.Push('out.limit', 'LIMIT', { def: 1 , led: false })] });

    /* ================= DESNA ZONA ===================================== */
    /* --- RED A: SINTISAJZER ------------------------------------------ */
    const oscRow = n => col([
      row([el('div', 'sub-lbl', { text: 'OSC ' + n }), el('div', 'grow'), C.Seg(`e1.osc${n}.wave`, WAVES, { w: 28, led: false })], { cls: 'center' }),
      C.grid([K(`e1.osc${n}.oct`, { label: 'OCTAVE', size: ks, param: { min: -3, max: 3, step: 1, def: 0, fmt: v => (v > 0 ? '+' : '') + v } }),
        K(`e1.osc${n}.detune`, { label: 'DETUNE', size: ks, param: { min: -1, max: 1, def: 0, unit: 'st' } }),
        K(`e1.osc${n}.pw`, { label: 'PW/PWM', size: ks, param: pct(.5) }),
        K(`e1.osc${n}.level`, { label: 'LEVEL', size: ks, param: pct(n === 'A' ? .8 : 0) })], 4, 0)
    ], { style: { gap: '3px' } });
    const oscMod = Mod('OSCILLATORS', 'S1', [
      oscRow('A'), oscRow('B'),
      C.grid([K('e1.sub', { label: 'SUB', size: ks, param: pct() }), K('e1.noise', { label: 'NOISE', size: ks, param: pct() }),
        K('e1.drift', { label: 'DRIFT', size: ks, param: pct(.15) }), K('e1.instab', { label: 'INSTAB', size: ks, param: pct(.1) }),
        K('e1.sat', { label: 'SATUR', size: ks, param: pct(.2) })], 5, 0)
    ], { cls: 'tight', head: [C.Push('e1.sync', 'SYNC', { color: 'amber' }), C.Push('e1.ring', 'X-MOD', { color: 'amber' })], style: { display: 'flex', flexDirection: 'column', gap: '4px' } });

    const fltMod = Mod('FILTER', 'S2', [
      C.Seg('e1.flt.type', ['LADDER', 'SVF', 'DIODE', 'RESON'], { w: 38 }),
      row([K('e1.flt.cut', { label: 'CUTOFF', size: 50, red: true, param: { min: 20, max: 20000, def: 2400, unit: 'Hz', skew: 'log' } }),
        K('e1.flt.res', { label: 'RESONANCE', size: 36, param: pct(.25) })], { style: { justifyContent: 'space-around', alignItems: 'flex-end', marginTop: '4px' } }),
      C.grid([K('e1.flt.drive', { label: 'DRIVE', size: ks, param: pct(.1) }), K('e1.flt.env', { label: 'ENV AMT', size: ks, param: bi(.3) }),
        K('e1.flt.key', { label: 'KEY TRK', size: ks, param: pct(.5) }), K('e1.flt.vel', { label: 'VELO', size: ks, param: pct(.2) }),
        K('e1.flt.hp', { label: 'HP CUT', size: ks, param: { min: 20, max: 2000, def: 20, unit: 'Hz', skew: 'log' } }), K('e1.flt.instab', { label: 'INSTAB', size: ks, param: pct() })], 3, 0)
    ], { cls: 'tight', head: [C.Push('e1.flt.slope', '24dB', { color: 'amber', def: 1 }), C.Push('e1.flt.selfosc', 'S-OSC', { color: 'red' })], style: { display: 'flex', flexDirection: 'column', gap: '4px' } });

    const adsr = (pre, d) => C.grid([K(pre + '.a', { label: 'ATTACK', size: ks, param: { min: .1, max: 10000, def: d[0], unit: 'ms', skew: 'log' } }),
      K(pre + '.d', { label: 'DECAY', size: ks, param: { min: 1, max: 10000, def: d[1], unit: 'ms', skew: 'log' } }),
      K(pre + '.s', { label: 'SUSTAIN', size: ks, param: pct(d[2]) }),
      K(pre + '.r', { label: 'RELEASE', size: ks, param: { min: 1, max: 20000, def: d[3], unit: 'ms', skew: 'log' } })], 4, 0);
    const envMod = Mod('ENVELOPES', 'S3', [
      el('div', 'sub-lbl', { text: 'AMP ENV' }), adsr('amp', [3, 400, .7, 500]),
      el('div', 'sub-lbl', { text: 'FILTER ENV' }), adsr('fenv', [2, 350, .2, 400]),
      C.grid([K('env.curve', { label: 'CURVE', size: ks, param: bi(0) }), K('env.velAmp', { label: 'VEL→AMP', size: ks, param: pct(.6) }),
        C.Push('env.loop', 'LOOP', { color: 'amber' }), C.Push('env.reset', 'RESET', { def: 1 })], 4, 0, { alignItems: 'center' })
    ], { cls: 'tight', head: [C.Push('env.legato', 'LEGATO', { color: 'amber' })], style: { display: 'flex', flexDirection: 'column', gap: '3px' } });

    const mixMod = Mod('ENGINE MIX · VOICE', 'S4', [
      C.grid(['E1', 'E2', 'E3', 'E4'].map((e, i) => K('mix.' + e.toLowerCase(), { label: e, size: ks, led: 'mix.' + e.toLowerCase() + '.on', param: { min: -48, max: 6, def: [0, -6, -12, -12][i], unit: 'dB' } })), 4, 0),
      C.Seg('voice.mode', ['POLY', 'MONO', 'UNISON'], { w: 52, led: false }),
      C.grid([K('voice.glide', { label: 'GLIDE', size: ks, param: { min: 0, max: 5000, def: 0, unit: 'ms' } }), K('voice.unison', { label: 'UNISON', size: ks, param: { min: 1, max: 8, def: 1, step: 1 } }),
        K('voice.uDetune', { label: 'U-DET', size: ks, param: pct(.2) }), K('voice.poly', { label: 'VOICES', size: ks, param: { min: 1, max: 32, def: 16, step: 1 } }),
        K('mix.rhy', { label: 'RHYTHM', size: ks, param: { min: -48, max: 6, def: 0, unit: 'dB' } }), K('mix.pan', { label: 'SPREAD', size: ks, param: pct(.3) }),
        K('voice.pbRange', { label: 'PB RNG', size: ks, param: { min: 1, max: 48, def: 2, step: 1, fmt: v => '±' + v } }), K('cal.tune', { label: 'TUNE', size: ks, param: { min: 415, max: 466, def: 440, fmt: v => v.toFixed(1) + 'Hz' } })], 4, 0)
    ], { cls: 'tight', style: { display: 'flex', flexDirection: 'column', gap: '5px' } });

    /* --- RED B: MASTER EFEKTI ---------------------------------------- */
    const gr = C.LedBar(8); MF.grBar = gr;
    const fx = (title, num, knobs, cols, head) => Mod(title, num, [C.grid(knobs, cols, 0)], { cls: 'tight', head });
    const comp = fx('COMP', 'M1', [
      K('mfx.comp.thr', { label: 'THRESH', size: ks, param: { min: -48, max: 0, def: -14, unit: 'dB' } }), K('mfx.comp.ratio', { label: 'RATIO', size: ks, param: { min: 1, max: 20, def: 3, fmt: v => v.toFixed(1) + ':1' } }),
      K('mfx.comp.att', { label: 'ATTACK', size: ks, param: { min: .1, max: 100, def: 10, unit: 'ms', skew: 'log' } }), K('mfx.comp.rel', { label: 'RELEASE', size: ks, param: { min: 10, max: 2000, def: 150, unit: 'ms', skew: 'log' } }),
      K('mfx.comp.make', { label: 'MAKEUP', size: ks, param: { min: 0, max: 24, def: 2, unit: 'dB' } }), K('mfx.comp.mix', { label: 'MIX', size: ks, param: pct(1) })], 3,
      [gr.el, C.Push('mfx.comp.on', 'ON', { def: 1 , led: false })]);
    const eq = fx('EQ', 'M2', [
      K('mfx.eq.lo', { label: 'LOW', size: ks, param: { min: -12, max: 12, def: 0, unit: 'dB' } }), K('mfx.eq.mid', { label: 'MID', size: ks, param: { min: -12, max: 12, def: 0, unit: 'dB' } }),
      K('mfx.eq.hi', { label: 'HIGH', size: ks, param: { min: -12, max: 12, def: 0, unit: 'dB' } }),
      K('mfx.eq.loF', { label: 'LO FREQ', size: ks, plain: true, param: { min: 30, max: 500, def: 120, unit: 'Hz', skew: 'log' } }), K('mfx.eq.midF', { label: 'MID FREQ', size: ks, plain: true, param: { min: 200, max: 8000, def: 1200, unit: 'Hz', skew: 'log' } }),
      K('mfx.eq.hiF', { label: 'HI FREQ', size: ks, plain: true, param: { min: 2000, max: 16000, def: 6000, unit: 'Hz', skew: 'log' } })], 3,
      [C.Push('mfx.eq.on', 'ON', { def: 1 , led: false })]);
    const sat = fx('SAT', 'M3', [
      K('mfx.sat.drive', { label: 'DRIVE', size: ks, red: true, param: pct(.2) }), K('mfx.sat.tone', { label: 'TONE', size: ks, param: bi(0) }),
      K('mfx.sat.bias', { label: 'BIAS', size: ks, param: bi(0) }), K('mfx.sat.mix', { label: 'MIX', size: ks, param: pct(1) })], 2,
      [C.Seg('mfx.sat.type', ['TAPE', 'TUBE'], { w: 30, led: false }), C.Push('mfx.sat.on', 'ON')]);
    const dly = fx('DELAY', 'M4', [
      K('mfx.dly.time', { label: 'TIME', size: ks, red: true, param: { min: 1, max: 2000, def: 375, unit: 'ms', skew: 'log' } }), K('mfx.dly.fb', { label: 'FEEDBK', size: ks, param: pct(.35) }),
      K('mfx.dly.tone', { label: 'TONE', size: ks, param: bi(-.2) }), K('mfx.dly.mod', { label: 'MOD', size: ks, param: pct(.1) }),
      K('mfx.dly.width', { label: 'WIDTH', size: ks, param: pct(.6) }), K('mfx.dly.mix', { label: 'MIX', size: ks, param: pct(.2) })], 3,
      [C.Push('mfx.dly.sync', 'SYNC', { color: 'amber', def: 1 , led: false }), C.Push('mfx.dly.ping', 'PING', { color: 'amber' , led: false }), C.Push('mfx.dly.on', 'ON')]);
    const rev = fx('REVERB', 'M5', [
      K('mfx.rev.size', { label: 'SIZE', size: ks, red: true, param: pct(.6) }), K('mfx.rev.decay', { label: 'DECAY', size: ks, param: { min: .2, max: 20, def: 2.8, fmt: v => v.toFixed(1) + 's', skew: 'log' } }),
      K('mfx.rev.damp', { label: 'DAMP', size: ks, param: pct(.4) }), K('mfx.rev.pre', { label: 'PREDLY', size: ks, param: { min: 0, max: 250, def: 18, unit: 'ms' } }),
      K('mfx.rev.width', { label: 'WIDTH', size: ks, param: pct(.8) }), K('mfx.rev.mix', { label: 'MIX', size: ks, param: pct(.22) })], 3,
      [C.Push('mfx.rev.freeze', 'FREEZE', { color: 'red' , led: false }), C.Push('mfx.rev.on', 'ON', { def: 1 , led: false })]);

    /* --- RED C: MAKROI + MODE/STATE ----------------------------------- */
    const names = ['INSTABILITY', 'DESTRUCTION', 'FRAGMENT', 'CHAOS', 'FEEDBACK', 'DECAY'];
    const macros = Mod('MACRO MAP', '05', [
      row(names.map(n => C.Macro('macro.' + n.toLowerCase(), n, { size: 92, inlineRead: true })), { style: { justifyContent: 'space-between', padding: '0 4px' } })
    ], { cls: 'tight', tag: 'DESNI KLIK → EDIT' });
    macros.addEventListener('contextmenu', e => { e.preventDefault(); Bridge.send({ type: 'action', name: 'editMacroMap' }); });

    P.def('state.current', { choices: STATES });
    P.def('mode.malfunction', { bool: true });
    const modeLcd = el('div', 'lcd', { style: { fontSize: '9.5px', textAlign: 'center', width: '118px' } });
    P.on('mode.malfunction', v => modeLcd.textContent = v ? 'MALFUNCTION' : 'MUSICAL'); modeLcd.textContent = 'MUSICAL';
    const short = ['NORMAL', 'UNSTBL', 'DEGRAD', 'COLLAPSE', 'RECOVER'];
    const stateRow = row(STATES.map((s, i) => { const b = C.Push(null, short[i], { color: i === 3 ? 'red' : i === 4 ? '' : 'amber', w: 46, onClick: () => P.set('state.current', i) });
      Bridge.on('engine', m => b.classList.toggle('live', m.state === i));
      P.on('state.current', v => b.classList.toggle('on', v === i)); b.classList.toggle('on', P.get('state.current') === i); return b; }), { style: { justifyContent: 'space-between', gap: '4px' } });
    const stateMod = Mod('MODE · STATE ENGINE', '06', [
      row([C.Toggle('mode.malfunction', 'MALF', 'MUSIC'), col([modeLcd, el('div', 'lbl small', { text: 'DVA KARAKTERA' })], { style: { gap: '4px' } }), el('div', 'grow'),
        K('state.time', { label: 'TRANSIT', size: 22, param: { min: 5, max: 20000, def: 800, unit: 'ms', skew: 'log' } }),
        K('state.intensity', { label: 'INTENS', size: 22, param: pct(.6) })], { cls: 'center', style: { gap: '6px', marginTop: '-6px' } }),
      stateRow
    ], { cls: 'tight', head: [C.Push('state.auto', 'AUTO', { color: 'amber' })], style: { display: 'flex', flexDirection: 'column', gap: '2px' } });

    const right = el('div', null, { style: { display: 'grid', gridTemplateRows: 'minmax(0, 1fr) 196px 160px', gap: '12px', minHeight: 0 } }, [
      el('div', null, { style: { display: 'grid', gridTemplateColumns: '300px 232px 248px minmax(0, 1fr)', gap: '12px', minHeight: 0 } }, [oscMod, fltMod, envMod, mixMod]),
      el('div', null, { style: { display: 'grid', gridTemplateColumns: '196px 176px 196px minmax(0, 1fr) 196px', gap: '12px', minHeight: 0 } }, [comp, eq, sat, dly, rev]),
      el('div', null, { style: { display: 'grid', gridTemplateColumns: 'minmax(0, 1fr) 330px', gap: '12px', minHeight: 0 } }, [macros, stateMod])
    ]);
    page.append(col([browser, monitor], { style: { gap: '12px', minHeight: 0 } }), right);
    return page;
  };

  /* Banana utičnica (dekorativna / patch tačka) */
  C.Jack = (c, label) => col([el('div', 'jack', { style: { '--c': c } }), el('div', 'lbl small', { text: label, style: { marginTop: '4px' } })], { style: { alignItems: 'center', gap: '2px' } });

  /* ================================================================
     ENGINES
     ================================================================ */
  Pages.ENGINES = function () {
    const page = el('div', 'page', { style: { gridTemplateColumns: 'repeat(4, minmax(0, 1fr))', gap: '12px' } });
    const ks = 30, g4 = (k) => C.grid(k, 4, 2);
    const pct = (d = 0) => ({ def: d, unit: '%' });

    /* E1 — UNSTABLE ANALOG */
    const osc = n => col([
      row([C.lbl('OSC ' + n), el('div', 'grow'), C.Seg(`e1.osc${n}.wave`, WAVES, { w: 30 })], { cls: 'center' }),
      g4([K(`e1.osc${n}.oct`, { label: 'OCTAVE', size: ks, param: { min: -3, max: 3, step: 1, def: 0, fmt: v => (v > 0 ? '+' : '') + v } }),
        K(`e1.osc${n}.detune`, { label: 'DETUNE', size: ks, param: { min: -1, max: 1, def: 0, unit: 'st' } }),
        K(`e1.osc${n}.pw`, { label: 'PW/PWM', size: ks, param: pct(.5) }),
        K(`e1.osc${n}.level`, { label: 'LEVEL', size: ks, param: pct(n === 'A' ? .8 : 0) })])
    ], { style: { gap: '6px' } });
    const e1 = Mod('UNSTABLE ANALOG', 'E1', [
      osc('A'), C.hsep(), osc('B'),
      row([C.Push('e1.sync', 'SYNC', { color: 'amber' }), C.Push('e1.ring', 'X-MOD', { color: 'amber' }), el('div', 'grow'),
        K('e1.sub', { label: 'SUB', size: 26, param: pct() }), K('e1.noise', { label: 'NOISE', size: 26, param: pct() })], { cls: 'center', style: { gap: '6px' } }),
      C.hsep(), C.lbl('NONLINEAR MODEL'),
      C.grid([K('e1.instab', { label: 'INSTAB', size: 24, param: pct(.1) }), K('e1.drift', { label: 'DRIFT', size: 24, param: pct(.15) }), K('e1.aging', { label: 'AGING', size: 24, param: pct() }),
        K('e1.thermal', { label: 'THERMAL', size: 24, param: pct(.05) }), K('e1.leak', { label: 'LEAK', size: 24, param: pct() }), K('e1.sat', { label: 'SATUR', size: 24, param: pct(.2) })], 6, 0),
      C.hsep(),
      row([C.lbl('FILTER'), el('div', 'grow'), C.Seg('e1.flt.type', ['LADDER', 'SVF', 'DIODE', 'RESON'], { w: 40 })], { cls: 'center' }),
      g4([K('e1.flt.cut', { label: 'CUTOFF', size: 36, red: true, param: { min: 20, max: 20000, def: 2400, unit: 'Hz', skew: 'log' } }), K('e1.flt.res', { label: 'RESO', size: ks, param: pct(.25) }),
        K('e1.flt.drive', { label: 'DRIVE', size: ks, param: pct(.1) }), K('e1.flt.instab', { label: 'INSTAB', size: ks, param: pct() })])
    ], { tag: 'NONLINEAR', style: { display: 'flex', flexDirection: 'column', gap: '6px' } });

    /* E2 — GRANULAR */
    const e2 = Mod('GRANULAR', 'E2', [
      C.Crt(272, 108, MF.Scope.grains),
      row([C.lbl('SOURCE'), el('div', 'grow'), C.Seg('e2.src', ['E1', 'E3', 'E4', 'BUS'], { w: 30 })], { cls: 'center', style: { marginTop: '12px' } }),
      g4([K('e2.size', { label: 'SIZE', size: ks, param: { min: 2, max: 500, def: 60, unit: 'ms', skew: 'log' } }), K('e2.density', { label: 'DENSITY', size: ks, param: { min: 1, max: 200, def: 24, step: 1, fmt: v => v + '/s' } }),
        K('e2.pos', { label: 'POSITION', size: ks, param: pct(.3) }), K('e2.scatter', { label: 'SCATTER', size: ks, param: pct(.2) }),
        K('e2.pitchRnd', { label: 'PITCH RND', size: ks, param: { min: 0, max: 24, def: 0, unit: 'st' } }), K('e2.overlap', { label: 'OVERLAP', size: ks, param: pct(.5) }),
        K('e2.stereo', { label: 'STEREO', size: ks, param: pct(.6) }), K('e2.frag', { label: 'FRAGMENT', size: ks, param: pct() })]),
      C.hsep(),
      row([C.Push('e2.reverse', 'REV', { color: 'amber' }), C.Push('e2.freeze', 'FREEZE', { color: 'red' }), C.Push('e2.randPat', 'RND PAT', { color: 'amber' }), C.Push('e2.capture', 'CAPTURE', { def: 1 })], { style: { justifyContent: 'space-between' } }),
      C.hsep(),
      row([K('e2.maxGrains', { label: 'MAX GRAINS', size: ks, plain: true, param: { min: 8, max: 512, def: 128, step: 8 } }), K('e2.buf', { label: 'BUFFER', size: ks, plain: true, param: { min: .25, max: 8, def: 2, fmt: v => v.toFixed(2) + 's' } }),
        K('e2.mix', { label: 'MIX', size: ks, param: pct(.5) })], { style: { justifyContent: 'space-between' } })
    ], { tag: 'NO SAMPLES', style: { display: 'flex', flexDirection: 'column', gap: '6px' } });

    /* E3 — DIGITAL CORRUPT */
    const corr = [['bits', 'BIT DEPTH'], ['rate', 'S/R REDUCE'], ['drop', 'DROPOUT'], ['glitch', 'BUF GLITCH'], ['fold', 'WAVEFOLD'], ['sfreeze', 'SPEC FREEZE'],
      ['smear', 'SPEC SMEAR'], ['shift', 'FREQ SHIFT'], ['phase', 'PHASE DISR'], ['artif', 'ARTIFACTS'], ['loss', 'DATA LOSS'], ['collapse', 'COLLAPSE']];
    const e3 = Mod('DIGITAL CORRUPT', 'E3', [
      C.grid(corr.map(([k, l], i) => K('e3.' + k, { label: l, size: 28, led: 'e3.' + k + '.on', param: k === 'bits' ? { min: 1, max: 24, def: 24, step: 1, fmt: v => v + ' bit' } : k === 'shift' ? { min: -1, max: 1, def: 0, unit: 'bi' } : pct() })), 3, 4, { justifyContent: 'space-around' }),
      C.hsep(),
      row([K('e3.seed', { label: 'ART SEED', size: 26, plain: true, param: { min: 0, max: 9999, step: 1, def: 1337 } }), K('e3.mix', { label: 'MIX', size: 30, param: pct(1) }),
        col([C.Push('e3.guard', 'PEAK GUARD', { def: 1 }), el('div', 'lbl small', { text: 'CEILING −0.3 dBFS' })], { style: { alignItems: 'center', gap: '4px' } })], { cls: 'center', style: { justifyContent: 'space-between' } })
    ], { tag: '12 MODULES', style: { display: 'flex', flexDirection: 'column', gap: '8px' } });

    /* E4 — FEEDBACK */
    const fbMeter = C.Meter({ w: 150, h: 80, title: 'FB', sub: 'LOOP GAIN · SAFE < 0' });
    MF.fbMeter = fbMeter;
    const e4 = Mod('FEEDBACK', 'E4', [
      row([K('e4.amount', { label: 'AMOUNT', size: 52, red: true, param: pct(.2) }), fbMeter.el], { cls: 'center', style: { justifyContent: 'space-between' } }),
      g4([K('e4.color', { label: 'COLOR', size: ks, param: { min: -1, max: 1, def: 0, unit: 'bi' } }), K('e4.reso', { label: 'RESO', size: ks, param: pct(.3) }),
        K('e4.delay', { label: 'DELAY', size: ks, param: { min: .1, max: 2000, def: 12, unit: 'ms', skew: 'log' } }), K('e4.xmod', { label: 'X-MOD', size: ks, param: pct() }),
        K('e4.instab', { label: 'INSTAB', size: ks, param: pct() }), K('e4.sat', { label: 'SATUR', size: ks, param: pct(.3) }),
        K('e4.modDepth', { label: 'MOD', size: ks, param: pct() }), K('e4.modRate', { label: 'MOD RATE', size: ks, param: { min: .01, max: 40, def: .5, unit: 'Hz', skew: 'log' } })]),
      C.hsep(),
      row([C.Toggle('e4.polarity', 'POS', 'NEG', { def: 1 }), C.Toggle('e4.scope', 'VOICE', 'GLOBAL', { def: 1 }),
        col([C.Push('e4.dc', 'DC BLOCK', { def: 1 }), C.Push('e4.limit', 'SAFE LIMIT', { def: 1, color: 'red' })], { style: { gap: '8px', alignItems: 'center' } })], { style: { justifyContent: 'space-between', alignItems: 'center' } })
    ], { tag: 'BOUNDED', style: { display: 'flex', flexDirection: 'column', gap: '8px' } });

    page.append(e1, e2, e3, e4);
    return page;
  };

  /* ================================================================
     RHYTHM
     ================================================================ */
  const VOICES = ['KICK', 'SNARE', 'HI-HAT', 'CLAP', 'TOM', 'METAL', 'INDUSTR', 'GLITCH'];
  const VMODELS = [['ANALOG', 'FM', 'SUB+CLICK'], ['NOISE+OSC', 'RESON', 'BROKEN'], ['METAL 6OSC', 'NOISE HP', 'RING'], ['MULTI-TRANS', 'DISPERS', 'NOISE LAYER'],
    ['TUNED', 'PITCH ENV', 'RESON'], ['FM BELL', 'INHARM', 'RESONATOR'], ['NONLIN OSC', 'NOISE BURST', 'CORRUPT'], ['ARTIFACT', 'FRAGMENT', 'STUTTER']];
  Pages.RHYTHM = function () {
    const page = el('div', 'page', { style: { gridTemplateColumns: '250px 1fr 250px', gap: '12px' } });
    const S = MF.Seq;
    P.def('rhy.lane', { min: 0, max: 7, step: 1, def: 0 });

    /* --- drum voices --------------------------------------------- */
    const vbtns = el('div', null, { style: { display: 'grid', gridTemplateColumns: '1fr 1fr', gap: '8px 10px' } }, VOICES.map((v, i) => {
      const b = C.Push(null, v, { w: 98, color: 'amber', onClick: () => P.set('rhy.lane', i) }); P.on('rhy.lane', l => b.classList.toggle('on', l === i)); b.classList.toggle('on', i === 0); return b; }));
    const voiceSets = VOICES.map((v, i) => {
      const id = p => `drum.${i}.${p}`;
      const set = col([
        row([C.lbl('MODEL'), el('div', 'grow'), C.Select(id('model'), VMODELS[i], { w: 130 })], { cls: 'center' }),
        C.grid([K(id('tune'), { label: 'TUNE', size: 27, param: { min: -24, max: 24, def: 0, unit: 'st' } }), K(id('decay'), { label: 'DECAY', size: 27, param: { min: 5, max: 4000, def: i === 2 ? 60 : 350, unit: 'ms', skew: 'log' } }),
          K(id('penv'), { label: 'PITCH ENV', size: 27, param: { def: i === 0 ? .6 : .1, unit: '%' } }), K(id('tone'), { label: 'TONE', size: 27, param: { def: .5, unit: '%' } }),
          K(id('noise'), { label: 'NOISE', size: 27, param: { def: [0, .6, .9, .8, 0, .1, .5, .3][i], unit: '%' } }), K(id('trans'), { label: 'CLICK/TRANS', size: 27, param: { def: .4, unit: '%' } }),
          K(id('reso'), { label: 'RESO', size: 27, param: { def: .2, unit: '%' } }), K(id('drive'), { label: 'SATUR', size: 27, param: { def: .15, unit: '%' } }),
          K(id('corrupt'), { label: 'CORRUPT', size: 27, param: { def: i === 7 ? .6 : 0, unit: '%' } }), K(id('level'), { label: 'LEVEL', size: 27, red: true, param: { min: -48, max: 6, def: 0, unit: 'dB' } }),
          K(id('pan'), { label: 'PAN', size: 27, param: { min: -1, max: 1, def: 0, unit: 'bi' } }), K(id('send'), { label: 'FX SEND', size: 27, param: { def: 0, unit: '%' } })], 3, 2)
      ], { style: { gap: '8px', display: i === 0 ? 'flex' : 'none' } });
      P.on('rhy.lane', l => set.style.display = l === i ? 'flex' : 'none');
      return set;
    });
    const drums = Mod('DRUM SYNTHESIS', 'R1', [vbtns, C.hsep(), ...voiceSets, C.hsep(),
      row([C.Push(null, 'AUDITION', { led: false, onClick: () => Bridge.send({ type: 'action', name: 'audition', lane: P.get('rhy.lane') }) }),
        C.Push(null, 'SAVE DRUM', { led: false, dark: true, onClick: () => Bridge.send({ type: 'action', name: 'saveDrum', lane: P.get('rhy.lane') }) })], { style: { justifyContent: 'space-between' } })
    ], { style: { display: 'flex', flexDirection: 'column', gap: '8px' } });

    /* --- sequencer ----------------------------------------------- */
    P.def('seq.length', { choices: ['16', '32', '64'] });
    P.def('seq.page', { choices: ['A', 'B', 'C', 'D'] });
    P.def('seq.edit', { choices: ['VELOCITY', 'PROBABILITY', 'RATCHET', 'PITCH', 'MOD'] });
    const grid = el('div', 'seq', { style: { gridTemplateColumns: '84px repeat(16, 1fr)', gridAutoRows: '27px' } });
    const ph = el('div', 'playhead', { style: { gridTemplateColumns: '84px repeat(16, 1fr)', marginBottom: '5px' } });
    const phCells = [el('span'), ...Array.from({ length: 16 }, () => el('i'))]; ph.append(...phCells);
    const cells = [];
    VOICES.forEach((v, l) => {
      const name = el('div', 'lane-name', { onclick: () => P.set('rhy.lane', l) }, [C.Led(`seq.mute.${l}`), el('span', null, { text: v })]);
      P.on('rhy.lane', x => name.classList.toggle('sel-lane', x === l)); name.classList.toggle('sel-lane', l === 0);
      grid.append(name);
      cells[l] = [];
      for (let s = 0; s < 16; s++) {
        const c = el('div', 'step' + (s % 4 === 0 ? ' beat' : ''), null, el('div', 'vel'));
        c.addEventListener('pointerdown', e => { const st = S.step(l, S.abs(s)); if (e.shiftKey) st.acc = !st.acc; else st.on = !st.on; S.changed(l); });
        grid.append(c); cells[l][s] = c;
      }
    });
    const bars = el('div', null, { style: { display: 'grid', gridTemplateColumns: '84px repeat(16, 1fr)', gap: '3px', height: '78px', alignItems: 'end' } });
    const barEls = [];
    bars.append(el('div', 'lbl small', { text: 'STEP EDIT', style: { alignSelf: 'center', textAlign: 'left' } }));
    for (let s = 0; s < 16; s++) {
      const b = el('div', null, { style: { position: 'relative', height: '100%', borderRadius: '2px', background: 'linear-gradient(180deg,#0b0c0d,#232629)', boxShadow: 'inset 0 1px 2px #000, 0 1px 0 rgba(255,255,255,.55)', cursor: 'ns-resize', touchAction: 'none' } });
      const f = el('div', null, { style: { position: 'absolute', left: '3px', right: '3px', bottom: '3px', background: 'linear-gradient(180deg,var(--phosphor),var(--phosphor-dim))', boxShadow: '0 0 6px rgba(143,247,201,.45)', borderRadius: '1px' } });
      b.append(f); bars.append(b); barEls.push(f);
      const at = e => { const r = b.getBoundingClientRect(); const n = Math.max(0, Math.min(1, (r.bottom - e.clientY) / r.height)); S.setField(P.get('rhy.lane'), S.abs(s), P.get('seq.edit'), n); };
      let d = false;
      b.addEventListener('pointerdown', e => { d = true; b.setPointerCapture(e.pointerId); at(e); });
      b.addEventListener('pointermove', e => d && at(e));
      b.addEventListener('pointerup', () => d = false);
    }
    function render() {
      const len = S.len(), pg = P.get('seq.page');
      for (let l = 0; l < 8; l++) for (let s = 0; s < 16; s++) {
        const a = pg * 16 + s, c = cells[l][s], st = S.step(l, a), out = a >= len;
        c.classList.toggle('on', st.on && !out); c.classList.toggle('acc', st.acc); c.style.opacity = out ? .25 : 1;
        c.firstChild.style.width = (st.vel * 100) + '%';
      }
      const l = P.get('rhy.lane'), f = P.get('seq.edit');
      for (let s = 0; s < 16; s++) barEls[s].style.height = `calc(${S.getField(l, pg * 16 + s, f) * 100}% - 6px)`;
    }
    S.onChange = render;
    ['seq.length', 'seq.page', 'rhy.lane', 'seq.edit'].forEach(id => P.on(id, render));
    P.on('seq.length', v => { if (P.get('seq.page') > [0, 1, 3][v]) P.set('seq.page', 0); });
    MF.seqPlayhead = step => { const pg = P.get('seq.page'); phCells.forEach((c, i) => i && c.classList.toggle('on', pg * 16 + i - 1 === step));
      cells.forEach(r => r.forEach((c, i) => c.classList.toggle('play', pg * 16 + i === step))); };
    render();

    const seq = Mod('STEP SEQUENCER', 'R2', [
      row([C.Seg('seq.length', ['16', '32', '64'], { label: 'LENGTH', w: 26 }), C.Seg('seq.page', ['A', 'B', 'C', 'D'], { label: 'PAGE', w: 22, dark: true }),
        C.Seg('seq.res', ['1/8', '1/16', '1/32', '1/16T'], { label: 'RESOLUTION', def: 1, w: 30 }), el('div', 'grow'),
        K('seq.swing', { label: 'SWING', size: 28, param: { def: 0, unit: '%' } }), K('seq.human', { label: 'HUMANIZE', size: 28, param: { def: 0, unit: '%' } }),
        col([C.Push('seq.run', 'RUN', { color: 'red', w: 46 }), C.Push('seq.poly', 'POLYMETER', { color: 'amber' })], { style: { gap: '6px', alignItems: 'center' } })], { style: { alignItems: 'flex-end', gap: '14px', marginBottom: '10px' } }),
      ph, grid,
      el('div', 'lbl small', { text: 'KLIK = STEP ON/OFF · SHIFT+KLIK = ACCENT · LED = MUTE', style: { textAlign: 'right', margin: '6px 0 10px' } }),
      row([C.Seg('seq.edit', ['VELOCITY', 'PROBABILITY', 'RATCHET', 'PITCH', 'MOD'], { w: 62, dark: true })], { style: { marginBottom: '8px', paddingLeft: '87px' } }),
      bars, C.hsep(),
      row([C.lbl('EUCLID'), K('euc.pulses', { label: 'PULSES', size: 26, param: { min: 0, max: 64, def: 4, step: 1 } }), K('euc.rot', { label: 'ROTATE', size: 26, param: { min: 0, max: 63, def: 0, step: 1 } }),
        C.Push(null, 'APPLY', { led: false, onClick: () => S.euclid(P.get('rhy.lane'), P.get('euc.pulses'), P.get('euc.rot')) }), el('div', 'grow'),
        C.Push(null, 'RANDOM', { led: false, dark: true, onClick: () => S.randomLane(P.get('rhy.lane')) }), C.Push(null, 'MUTATE', { led: false, dark: true, onClick: () => S.mutate(.12) }),
        C.Push(null, 'CLEAR', { led: false, dark: true, onClick: () => S.clear(P.get('rhy.lane')) }),
        C.Push(null, 'SAVE PAT', { led: false, onClick: () => Bridge.send({ type: 'action', name: 'savePattern', data: S.data }) })], { cls: 'center', style: { gap: '10px' } })
    ], { tag: 'HOST SYNC · NO DRIFT' });

    /* --- generator + trigger ------------------------------------- */
    P.def('gen.seed', { min: 0, max: 99999, step: 1, def: 4219 });
    const seedLcd = el('div', 'lcd', { style: { fontSize: '16px', textAlign: 'center', flex: 1 } });
    P.on('gen.seed', v => seedLcd.textContent = String(v).padStart(5, '0')); seedLcd.textContent = '04219';
    const gen = Mod('PATTERN GENERATOR', 'R3', [
      C.Select('gen.style', ['INDUSTRIAL', 'GLITCH', 'BROKEN BEATS', 'IRREGULAR', 'AMBIENT PULSE', 'POLYRHYTHM', 'EUCLIDEAN', 'RANDOM PERC', 'EXPERIMENTAL'], { w: 222 }),
      C.grid([['density', 'DENSITY', .5], ['complex', 'COMPLEX', .4], ['random', 'RANDOM', .3], ['prob', 'PROB', .8], ['swing', 'SWING', .1], ['variation', 'VARIAT', .3], ['repeat', 'REPEAT', .6], ['instab', 'INSTAB', .2]]
        .map(([k, l, d]) => K('gen.' + k, { label: l, size: 24, param: { def: d, unit: '%' } })), 4, 0, { marginTop: '4px' }),
      row([C.Push(null, '−', { led: false, dark: true, onClick: () => P.set('gen.seed', P.get('gen.seed') - 1) }), seedLcd,
        C.Push(null, '+', { led: false, dark: true, onClick: () => P.set('gen.seed', P.get('gen.seed') + 1) })], { cls: 'center', style: { gap: '6px', marginTop: '2px' } }),
      row([C.Push(null, 'DICE', { led: false, dark: true, onClick: () => P.set('gen.seed', Math.floor(Math.random() * 99999)) }), el('div', 'grow'),
        C.Push(null, 'GENERATE', { color: 'amber', w: 110, onClick: () => S.generate() })], { style: { marginTop: '6px' } })
    ], { dark: true });
    const trig = Mod('ONE-NOTE TRIGGER', 'R4', [
      C.Seg('trig.mode', ['GATE', 'LATCH', 'ONE SHOT'], { w: 52, color: 'red' }),
      row([col([C.lbl('TRIG NOTE', 'small'), C.Select('trig.note', Array.from({ length: 128 }, (_, n) => ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'][n % 12] + (Math.floor(n / 12) - 2) + '  ·  ' + n), { def: 36, w: 108 })], { style: { gap: '4px' } }),
        col([C.lbl('TARGET', 'small'), C.Select('trig.target', ['PATTERN', 'VARIATION', 'SECTION', 'DRUM', 'LAYER'], { w: 108 })], { style: { gap: '4px' } })], { style: { marginTop: '8px', justifyContent: 'space-between' } }),
      row([C.Push('midi.learn', 'MIDI LEARN', { color: 'red' }), C.Push('trig.quant', 'QUANT START', { def: 1 })], { style: { marginTop: '8px', justifyContent: 'space-between' } })
    ]);
    const mods = Mod('RHYTHM → MOD', 'R5', [
      C.grid([K('rmod.pitch', { label: 'PITCH', size: 20, param: { min: -1, max: 1, def: 0, unit: 'bi' }, noVal: true }), K('rmod.cut', { label: 'CUTOFF', size: 20, param: { min: -1, max: 1, def: 0, unit: 'bi' }, noVal: true }),
        K('rmod.grain', { label: 'GRAIN', size: 20, param: { min: -1, max: 1, def: 0, unit: 'bi' }, noVal: true }), K('rmod.corr', { label: 'CORRUPT', size: 20, param: { min: -1, max: 1, def: 0, unit: 'bi' }, noVal: true }),
        K('rmod.fb', { label: 'FEEDBK', size: 20, param: { min: -1, max: 1, def: 0, unit: 'bi' }, noVal: true }), K('rmod.chaos', { label: 'CHAOS', size: 20, param: { min: -1, max: 1, def: 0, unit: 'bi' }, noVal: true }),
        K('rmod.fx', { label: 'FX', size: 20, param: { min: -1, max: 1, def: 0, unit: 'bi' }, noVal: true }), K('rmod.master', { label: 'MASTER', size: 20, param: { min: -1, max: 1, def: 0, unit: 'bi' }, noVal: true })], 4, 0)
    ], { style: { flex: 1 } });
    page.append(drums, seq, col([gen, trig, mods], { style: { gap: '12px' } }));
    return page;
  };

  /* ================================================================
     MODULATION — 24 slota Chaos Modulation Matrix
     ================================================================ */
  Pages.MODULATION = function () {
    const page = el('div', 'page', { style: { gridTemplateColumns: 'repeat(4, minmax(0, 1fr))', gridTemplateRows: 'auto 1fr', gap: '12px' } });
    const table = (from) => {
      const t = el('table', 'mtx');
      t.append(el('tr', null, null, ['#', 'SOURCE', 'DESTINATION', 'AMOUNT', 'POL', ''].map(h => el('th', null, { text: h }))));
      for (let i = from; i < from + 12; i++) {
        const id = 'mm.' + i;
        t.append(el('tr', null, null, [el('td', 'n', { text: String(i + 1).padStart(2, '0') }),
          el('td', null, { style: { width: '150px' } }, C.Select(id + '.src', MOD_SRC, { def: [1, 13, 24, 17][i] || 0 })),
          el('td', null, { style: { width: '160px' } }, C.Select(id + '.dst', MOD_DST, { def: [5, 17, 12, 8][i] || 0 })),
          el('td', null, null, C.Fader(id + '.amt', { w: 150, param: { min: -1, max: 1, def: [.35, .5, -.25, .6][i] || 0, unit: 'bi' } })),
          el('td', null, null, C.Seg(id + '.pol', ['BI', 'UNI'], { w: 22, led: false })),
          el('td', null, null, C.Led(id + '.on', 'amber'))]));
      }
      return t;
    };
    const mtx = Mod('CHAOS MODULATION MATRIX · 24 SLOTS', 'M1', [row([table(0), el('div', 'sep', { style: { background: '#000', boxShadow: '1px 0 0 rgba(255,255,255,.12)' } }), table(12)], { style: { gap: '14px' } })],
      { dark: true, style: { gridColumn: '1 / span 4' }, tag: 'MULTI-SRC → MULTI-DST' });

    P.def('lfo.sel', { choices: ['1', '2', '3', '4'] });
    const shapes = ['SINE', 'TRIANGLE', 'SQUARE', 'RND STEP', 'RND SMOOTH', 'S & H', 'BROWNIAN', 'CHAOTIC'];
    const lfoSets = [0, 1, 2, 3].map(n => {
      const id = p => `lfo.${n}.${p}`;
      const s = col([row([C.Select(id('shape'), shapes, { w: 120, def: n }), el('div', 'grow'), C.Push(id('sync'), 'SYNC', { color: 'amber' }), C.Push(id('retrig'), 'RETRIG', { color: 'amber' })], { cls: 'center', style: { gap: '6px' } }),
        row([K(id('rate'), { label: 'RATE', size: 32, red: true, param: { min: .01, max: 50, def: [.5, 2, .12, 7][n], unit: 'Hz', skew: 'log' } }), K(id('phase'), { label: 'PHASE', size: 28, param: { min: 0, max: 360, def: 0, step: 1, fmt: v => v + '°' } }),
          K(id('smooth'), { label: 'SMOOTH', size: 28, param: { def: 0, unit: '%' } }), K(id('seed'), { label: 'SEED', size: 28, plain: true, param: { min: 0, max: 999, step: 1, def: 17 + n } })], { style: { justifyContent: 'space-between', marginTop: '6px' } })],
      { style: { display: n ? 'none' : 'flex', gap: '4px' } });
      P.on('lfo.sel', v => s.style.display = v === n ? 'flex' : 'none');
      return s;
    });
    const lfo = Mod('LFO', 'M2', [row([C.Seg('lfo.sel', ['LFO 1', 'LFO 2', 'LFO 3', 'LFO 4'], { w: 40 })]), el('div', null, { style: { height: '10px' } }), C.Crt(268, 56, MF.Scope.lfo), el('div', null, { style: { height: '10px' } }), ...lfoSets]);

    const rnd = Mod('RANDOM · DRIFT · PROB', 'M3', [
      C.lbl('RANDOM GEN 1–4 · RATE', 'small'),
      row([1, 2, 3, 4].map(n => K('rnd.' + n + '.rate', { label: 'RND ' + n, size: 26, param: { min: .01, max: 40, def: n, unit: 'Hz', skew: 'log' } })), { style: { justifyContent: 'space-between' } }),
      C.hsep(),
      row([K('drift.1.depth', { label: 'DRIFT 1', size: 26, param: { def: .2, unit: '%' } }), K('drift.2.depth', { label: 'DRIFT 2', size: 26, param: { def: .1, unit: '%' } }), C.sep(),
        K('prob.1', { label: 'PROB 1', size: 26, param: { def: .5, unit: '%' } }), K('prob.2', { label: 'PROB 2', size: 26, param: { def: .25, unit: '%' } })], { style: { justifyContent: 'space-between' } }),
      C.hsep(),
      row([C.lbl('GLOBAL SEED', 'small'), el('div', 'grow'), K('mod.seed', { label: '', size: 24, plain: true, param: { min: 0, max: 99999, step: 1, def: 777 } })], { cls: 'center' })
    ], { style: { display: 'flex', flexDirection: 'column', gap: '6px' } });

    P.def('env.sel', { choices: ['1', '2', '3', '4'] });
    const envSets = [0, 1, 2, 3].map(n => {
      const id = p => `env.${n}.${p}`;
      const s = row([K(id('a'), { label: 'ATTACK', size: 28, param: { min: .1, max: 10000, def: 4, unit: 'ms', skew: 'log' } }), K(id('d'), { label: 'DECAY', size: 28, param: { min: 1, max: 10000, def: 300, unit: 'ms', skew: 'log' } }),
        K(id('s'), { label: 'SUSTAIN', size: 28, param: { def: .6, unit: '%' } }), K(id('r'), { label: 'RELEASE', size: 28, param: { min: 1, max: 20000, def: 600, unit: 'ms', skew: 'log' } })], { style: { display: n ? 'none' : 'flex', justifyContent: 'space-between' } });
      P.on('env.sel', v => s.style.display = v === n ? 'flex' : 'none');
      return s;
    });
    const env = Mod('ENVELOPES', 'M4', [row([C.Seg('env.sel', ['ENV 1', 'ENV 2', 'ENV 3', 'ENV 4'], { w: 40 })]), el('div', null, { style: { height: '10px' } }), C.Crt(268, 56, MF.Scope.env), el('div', null, { style: { height: '10px' } }), ...envSets]);

    const chaos = Mod('CHAOS GENERATOR', 'M5', [C.Crt(268, 120, MF.Scope.lorenz), el('div', null, { style: { height: '10px' } }),
      row([K('chaos.rate', { label: 'RATE', size: 28, param: { def: .3, unit: '%' } }), K('chaos.sigma', { label: 'σ', size: 28, param: { min: 1, max: 20, def: 10 } }),
        K('chaos.rho', { label: 'ρ', size: 28, param: { min: 10, max: 50, def: 28 } }), K('chaos.beta', { label: 'β', size: 28, param: { min: .5, max: 5, def: 2.67 } })], { style: { justifyContent: 'space-between' } })
    ], { dark: true, tag: 'LORENZ' });

    page.append(mtx, lfo, rnd, env, chaos);
    return page;
  };

  /* ================================================================
     ROUTING
     ================================================================ */
  Pages.ROUTING = function () {
    const page = el('div', 'page', { style: { gridTemplateColumns: '1fr 320px', gap: '12px' } });
    const svgEl = MF.Routing.build();
    const diagram = Mod('SIGNAL FLOW · PATCH BAY', 'X1', [svgEl], { tag: 'KABLOVI = AKTIVNE RUTE', style: { display: 'flex', minHeight: 0 } });

    const names = ['E1', 'E2', 'E3', 'E4'];
    const fbm = el('div', null, { style: { display: 'grid', gridTemplateColumns: '34px repeat(4, 1fr)', alignItems: 'center', rowGap: '0' } });
    fbm.append(el('div', 'lbl small', { text: 'SRC↓' }), ...names.map(n => el('div', 'lbl small', { text: '→' + n })));
    names.forEach((s, i) => {
      fbm.append(el('div', 'lbl', { text: s }));
      names.forEach((d, j) => fbm.append(K(`fb.${i}.${j}`, { size: 22, plain: i === j, param: { min: -1, max: 1, def: (i === 3 && j === 0) ? .25 : 0, unit: 'bi' }, noVal: true })));
    });
    const side = col([
      Mod('FEEDBACK ROUTING MATRIX', 'X2', [fbm, el('div', 'lbl small', { text: 'DIJAGONALA = SELF-FEEDBACK · ± POLARITET', style: { marginTop: '6px' } })]),
      Mod('BUS & FX ROUTING', 'X3', [
        C.Seg('rt.fxMode', ['SERIAL', 'PARALLEL', 'SEND/RTN'], { w: 58, label: 'FX RACK MODE' }), C.hsep(),
        row([K('rt.sendA', { label: 'SEND A', size: 28, param: { def: .2, unit: '%' } }), K('rt.sendB', { label: 'SEND B', size: 28, param: { def: 0, unit: '%' } }),
          K('rt.ret', { label: 'RETURN', size: 28, param: { def: .8, unit: '%' } }), K('rt.rhyBus', { label: 'RHY→BUS', size: 28, param: { def: 1, unit: '%' } })], { style: { justifyContent: 'space-between' } }), C.hsep(),
        row([C.Push('rt.e1gran', 'E1→GRAN', { def: 1, color: 'amber' }), C.Push('rt.rhygran', 'RHY→GRAN', { color: 'amber' }), C.Push('rt.buscorr', 'BUS→E3', { def: 1, color: 'amber' })], { style: { justifyContent: 'space-between' } })
      ], { style: { display: 'flex', flexDirection: 'column', gap: '8px' } }),
      Mod('GLOBAL SAFETY', 'X4', [row([C.Push('safe.dc', 'DC PROT', { def: 1 }), C.Push('safe.limit', 'LIMITER', { def: 1 }), C.Push('safe.mute', 'PANIC', { color: 'red' })], { style: { justifyContent: 'space-between' } })], { style: { flex: 1 } })
    ], { style: { gap: '12px' } });
    page.append(diagram, side);
    return page;
  };

  /* ================================================================
     EFFECTS — 8 slotova
     ================================================================ */
  Pages.EFFECTS = function () {
    const page = el('div', 'page', { style: { gridTemplateColumns: '1fr 300px', gap: '12px' } });
    const FX = MF.FX_REGISTRY;
    const slots = col([], { style: { gap: '5px' } });
    for (let i = 0; i < 8; i++) {
      const id = p => `fx.${i}.${p}`;
      const status = el('div', 'lbl small', { style: { textAlign: 'left', marginTop: '5px' } });
      const knobHost = row([], { style: { gap: '4px', justifyContent: 'flex-start' } });
      const knobSets = FX.map((fx, f) => { const r = row(fx.params.map((pn, k) => K(id(`p${k}`), { label: pn, size: 20, noVal: true, cls: 'tiny', param: { def: .5, unit: '%' } })), { style: { gap: '4px', display: 'none' } }); knobHost.append(r); return r; });
      const sel = C.Select(id('type'), FX.map(f => f.name), { w: 150, def: i === 0 ? 1 : i === 1 ? 2 : 0 });
      const slot = el('div', 'fxslot', null, [el('div', 'no', { text: i + 1 }), col([sel, status], { style: { gap: '0' } }), knobHost,
        row([K(id('mix'), { label: 'MIX', size: 26, red: true, noVal: true, param: { def: .35, unit: '%' } }), col([C.Push(id('bypass'), 'BYPASS', { color: 'red' }), C.Seg(id('route'), ['SER', 'PAR'], { w: 24, led: false })], { style: { gap: '6px', alignItems: 'flex-end' } })], { cls: 'center', style: { gap: '10px' } })]);
      const upd = () => { const t = P.get(id('type')); knobSets.forEach((r, f) => r.style.display = f === t ? 'flex' : 'none'); status.textContent = FX[t].status; slot.classList.toggle('bypassed', !!P.get(id('bypass')) || t === 0); };
      P.on(id('type'), upd); P.on(id('bypass'), upd); upd();
      slots.append(slot);
    }
    const rackMeters = [C.Meter({ w: 116, h: 70, title: 'IN', sub: 'RACK INPUT' }), C.Meter({ w: 116, h: 70, title: 'OUT', sub: 'RACK OUTPUT' })];
    MF.rackMeters = rackMeters;
    const side = col([
      Mod('RACK I/O', 'F9', [row(rackMeters.map(m => m.el), { style: { justifyContent: 'space-between' } }),
        row([K('fx.in', { label: 'INPUT', size: 32, param: { min: -24, max: 12, def: 0, unit: 'dB' } }), K('fx.out', { label: 'OUTPUT', size: 32, param: { min: -24, max: 12, def: 0, unit: 'dB' } }), K('fx.dry', { label: 'DRY/WET', size: 32, red: true, param: { def: 1, unit: '%' } })], { style: { justifyContent: 'space-between', marginTop: '10px' } })]),
      Mod('DSP MODULE REGISTRY', 'F10', [el('div', 'lcd', { style: { fontSize: '10px', lineHeight: '16px', whiteSpace: 'normal' }, html:
        FX.map(f => `<span style="color:${f.ok ? 'var(--phosphor)' : 'var(--led-amber)'}">${f.ok ? '■' : '□'}</span> ${f.name} <span class="dim">· ${f.status}</span>`).join('<br>') +
          '<br><br><span class="dim">Ugovor modula (C++):<br>prepare() · process() · reset()<br>getParams() → id, ime, opseg<br>getState() / setState()<br><br>CHESTITKA! (Kowloyd/chestitka) i PROSTOR? (Kowloyd/prostor) su ugrađeni neizmijenjeni; parametri su njihovi originalni.</span>' }),
        el('div', 'lbl small', { text: 'IZVOR: MF.FX_REGISTRY ↔ C++ FxModule', style: { marginTop: '8px' } })], { style: { flex: 1 }, dark: true })
    ], { style: { gap: '12px' } });
    page.append(Mod('MASTER EFFECTS RACK · 8 SLOTS', 'F1', [slots], { tag: 'SERIAL / PARALLEL / SEND' }), side);
    return page;
  };

  /* ================================================================
     ADVANCED
     ================================================================ */
  Pages.ADVANCED = function () {
    const page = el('div', 'page', { style: { gridTemplateColumns: 'repeat(4, minmax(0, 1fr))', gridTemplateRows: '1fr 1fr', gap: '12px' } });
    const cpu = C.Meter({ w: 122, h: 76, title: 'CPU', sub: 'DSP LOAD %' }), ram = C.Meter({ w: 122, h: 76, title: 'RAM', sub: 'MB · 200–500' });
    MF.cpuMeters = [cpu, ram];
    page.append(
      Mod('PERFORMANCE PROFILE', 'A1', [C.Seg('perf.profile', ['ECO', 'NORMAL', 'EXTREME'], { def: 1, w: 62, color: 'red' }),
        el('div', 'lcd', { style: { marginTop: '12px', fontSize: '10px', lineHeight: '15px', whiteSpace: 'normal' }, html: 'ECO · smanjena gustina zrna<br>NORMAL · do 32 glasa<br>EXTREME · max spectral / FB' }),
        row([cpu.el, ram.el], { style: { marginTop: '12px', justifyContent: 'space-between', gap: '6px' } })], { style: { gridRow: 'span 1' } }),
      Mod('VOICE ARCHITECTURE', 'A2', [C.Seg('voice.mode', ['POLY', 'MONO', 'UNISON'], { w: 56 }),
        C.grid([K('voice.poly', { label: 'POLYPHONY', size: 30, red: true, param: { min: 1, max: 32, def: 16, step: 1 } }), K('voice.unison', { label: 'UNISON', size: 30, param: { min: 1, max: 8, def: 1, step: 1 } }),
          K('voice.uDetune', { label: 'U-DETUNE', size: 30, param: { def: .2, unit: '%' } }), K('voice.uSpread', { label: 'U-SPREAD', size: 30, param: { def: .5, unit: '%' } }),
          K('voice.glide', { label: 'PORTAMENTO', size: 30, param: { min: 0, max: 5000, def: 0, unit: 'ms' } }), K('voice.pbRange', { label: 'PB RANGE', size: 30, param: { min: 1, max: 48, def: 2, step: 1, fmt: v => '±' + v } })], 3, 2, { marginTop: '12px' }),
        row([C.Push('voice.legato', 'LEGATO', { color: 'amber' }), C.Push('voice.sustain', 'SUSTAIN', { def: 1 }), C.Push('voice.steal', 'STEAL OLD', { def: 1 })], { style: { justifyContent: 'space-between', marginTop: '8px' } })]),
      Mod('MIDI · MPE', 'A3', [row([C.Push('midi.mpe', 'MPE', { color: 'amber' }), C.Push('midi.learn', 'MIDI LEARN', { color: 'red' }), C.Push(null, 'CLEAR MAP', { led: false, dark: true, onClick: () => Bridge.send({ type: 'action', name: 'clearMidiMap' }) })], { style: { justifyContent: 'space-between' } }),
        row([col([C.lbl('CHANNEL', 'small'), C.Select('midi.ch', ['OMNI', ...Array.from({ length: 16 }, (_, i) => 'CH ' + (i + 1))], { w: 100 })], { style: { gap: '4px' } }),
          col([C.lbl('MPE ZONE', 'small'), C.Select('midi.zone', ['LOWER', 'UPPER'], { w: 100 })], { style: { gap: '4px' } })], { style: { justifyContent: 'space-between', marginTop: '12px' } }),
        row([K('midi.mpeBend', { label: 'MPE BEND', size: 28, param: { min: 1, max: 96, def: 48, step: 1, fmt: v => '±' + v } }), K('midi.atCurve', { label: 'AT CURVE', size: 28, param: { min: -1, max: 1, def: 0, unit: 'bi' } }), K('midi.velCurve', { label: 'VEL CURVE', size: 28, param: { min: -1, max: 1, def: 0, unit: 'bi' } })], { style: { justifyContent: 'space-between', marginTop: '10px' } })]),
      Mod('OUTPUT STAGE', 'A4', [row([K('out.ceiling', { label: 'CEILING', size: 34, red: true, param: { min: -12, max: 0, def: -.3, unit: 'dB' } }), K('out.width', { label: 'WIDTH', size: 34, param: { def: .5, unit: '%' } })], { style: { justifyContent: 'space-around' } }),
        row([C.Push('out.dc', 'DC BLOCK', { def: 1 }), C.Push('out.limit', 'BRICKWALL', { def: 1 }), C.Push('out.dither', 'DITHER')], { style: { justifyContent: 'space-between', marginTop: '10px' } })]),
      Mod('DSP QUALITY', 'A5', [C.Seg('dsp.os', ['1×', '2×', '4×', '8×'], { def: 1, w: 30, label: 'OVERSAMPLING' }), el('div', null, { style: { height: '10px' } }),
        C.Seg('dsp.fft', ['512', '1024', '2048', '4096'], { def: 2, w: 34, label: 'FFT SIZE (SPECTRAL)' }), el('div', null, { style: { height: '10px' } }),
        row([C.Push('dsp.osOffline', 'HQ RENDER', { def: 1 }), C.Push('dsp.simd', 'SIMD/NEON', { def: 1 })], { style: { gap: '14px' } })]),
      Mod('GRANULAR SCHEDULER', 'A6', [row([K('dsp.grainLimit', { label: 'GRAIN LIMIT', size: 32, red: true, param: { min: 16, max: 1024, def: 256, step: 16 } }), K('dsp.grainVoices', { label: 'GRAIN VOICES', size: 32, param: { min: 1, max: 32, def: 8, step: 1 } })], { style: { justifyContent: 'space-around' } }),
        C.Push('dsp.adaptive', 'ADAPTIVE SCHEDULING', { def: 1 })], { style: { display: 'flex', flexDirection: 'column', gap: '12px', alignItems: 'stretch' } }),
      Mod('ANALOG CALIBRATION', 'A7', [C.grid([K('cal.tune', { label: 'MASTER TUNE', size: 30, param: { min: 415, max: 466, def: 440, fmt: v => v.toFixed(1) + 'Hz' } }), K('cal.age', { label: 'GLOBAL AGE', size: 30, param: { def: 0, unit: '%' } }),
        K('cal.temp', { label: 'TEMPERATURE', size: 30, param: { min: 0, max: 60, def: 25, fmt: v => v.toFixed(0) + '°C' } }), K('cal.tol', { label: 'TOLERANCE', size: 30, param: { def: .1, unit: '%' } }),
        K('cal.voiceVar', { label: 'VOICE VAR', size: 30, param: { def: .15, unit: '%' } }), K('cal.seed', { label: 'UNIT SEED', size: 30, plain: true, param: { min: 0, max: 9999, step: 1, def: 344 } })], 3, 2)]),
      Mod('SYSTEM', 'A8', [el('div', 'lcd', { style: { fontSize: '10px', lineHeight: '16px', whiteSpace: 'normal' }, html: '' }),
        row([C.Push(null, 'EXPORT STATE', { led: false, onClick: () => MF.App.exportState() }), C.Push(null, 'RESET ALL', { led: false, dark: true, onClick: () => P.list().forEach(d => P.reset(d.id)) })], { style: { justifyContent: 'space-between', marginTop: '10px' } })], { dark: true })
    );
    const sys = page.lastChild.querySelector('.lcd');
    MF.sysLcd = sys;
    return page;
  };
})();
