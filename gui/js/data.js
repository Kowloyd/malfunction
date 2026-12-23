/* =====================================================================
   MALFUNCTION GUI — MODELI PODATAKA
   Preset lista (placeholder dok host ne pošalje pravu) · FX registry ·
   Sekvencer model + proceduralni generator (deterministički seed)
   ===================================================================== */
(() => {
  const { Params: P, Bridge } = MF;

  /* ---------------- PRESETS ------------------------------------------
     Raspodjela 1:1 sa specifikacijom (13.): ukupno 1000 factory + 500 user.
     Imena su generisana placeholder-i. Host zamjenjuje listu porukom
     {type:'presetList', items:[{name,cat,bank,desc,fav}]}.
     ------------------------------------------------------------------ */
  const cats = ['ANALOG', 'LEADS', 'KEYS', 'BASS', 'GRANULAR', 'DIGITAL', 'FEEDBACK', 'SND DESIGN', 'SEQUENCE', 'DRUMS & RHY'];
  const counts = [100, 100, 80, 100, 100, 100, 80, 100, 90, 150];
  const A = ['RUSTED', 'COLD', 'BROKEN', 'HOLLOW', 'ORBITAL', 'MAGNETIC', 'DEAD', 'SILENT', 'FERRIC', 'BURNT', 'STATIC', 'LEAKING', 'HEAVY', 'GLASS', 'CARBON', 'NEON', 'TESLA', 'VACUUM', 'GRID', 'RADIANT'];
  const N = ['VALVE', 'SIGNAL', 'RELAY', 'CIRCUIT', 'PULSE', 'TRANSMITTER', 'FURNACE', 'MACHINE', 'GENERATOR', 'TERMINAL', 'COIL', 'CARRIER', 'REACTOR', 'TAPE', 'CORE', 'BEACON', 'DRONE', 'FOUNDRY', 'MATRIX', 'CHAMBER'];
  const D = ['Spori drift oscilatora, topla saturacija.', 'Granularni oblak iz internog bafera E1.', 'Bit-redukcija i spektralno razmazivanje.', 'Kontrolisana povratna sprega, sigurni limit.',
    'Proceduralni industrijski ritam, seed zaključan.', 'Nestabilan ladder filter na rubu samooscilacije.', 'Fragmentirani transijenti, glitch perkusije.', 'Degradacija signala kroz STATE ENGINE.'];
  const rnd = MF.rng(1000);
  const items = []; let no = 1;
  counts.forEach((n, c) => { for (let k = 0; k < n; k++) items.push({ i: items.length, no: no++, bank: 0, cat: c, fav: rnd() < .04,
    name: A[Math.floor(rnd() * A.length)] + ' ' + N[Math.floor(rnd() * N.length)] + (rnd() < .35 ? ' ' + ['II', 'MK2', 'X', '7U', '344', '504'][Math.floor(rnd() * 6)] : ''), desc: D[Math.floor(rnd() * D.length)] }); });
  for (let k = 0; k < 500; k++) items.push({ i: items.length, no: k + 1, bank: 1, cat: -1, fav: false, name: k < 3 ? ['MY FIRST MALF', 'LIVE SET KICK', 'DRONE 01'][k] : '— EMPTY SLOT —', desc: k < 3 ? 'Korisnički preset.' : 'Slobodan slot.' });
  MF.Presets = { cats, items };
  Bridge.on('presetList', m => { MF.Presets.items = m.items.map((p, i) => Object.assign({ i, no: i + 1, fav: false, desc: '' }, p)); P.set('preset.index', 0, 'host'); });

  /* ---------------- FX REGISTRY --------------------------------------
     Svaki unos odgovara jednom C++ FxModule-u u MALFUNCTION rack-u.
     Imena parametara se popunjavaju iz STVARNOG izvornog koda
     CHESTITKA! i PROSTOR? — ovdje NIJE izmišljen DSP (spec 11.).
     ------------------------------------------------------------------ */
  MF.FX_REGISTRY = [
    { id: 'none', name: '— EMPTY —', params: [], ok: true, status: 'SLOT SLOBODAN' },
    { id: 'chestitka', name: 'CHESTITKA!', ok: true, status: 'ORIGINALNI DSP · v1.4.0',
      params: ['DELAY', 'GRAIN', 'DENS', 'PITCH', 'MOD', 'FDBK', 'TONE', 'SPREAD', 'MODE', 'QUANT', 'FB TYPE', 'FREEZE'] },
    { id: 'prostor', name: 'PROSTOR?', ok: true, status: 'ORIGINALNI DSP · v1.1',
      params: ['MODE', 'DECAY', 'PRE', 'HI', 'LO', 'MOD', 'RATE', 'DELAY', 'FDBK', 'BAL', 'DYN', 'INF'] }
  ];
  Bridge.on('fxRegistry', m => { /* host može poslati pravi opis modula: {items:[{id,name,params,ok,status}]} */ MF.FX_REGISTRY.splice(0, MF.FX_REGISTRY.length, ...m.items); });

  /* ---------------- SEQUENCER MODEL ---------------------------------- */
  const LANES = 8, MAX = 64;
  const blank = () => ({ on: false, vel: .8, prob: 1, acc: false, ratch: 0, pitch: .5, mod: 0 });
  const data = Array.from({ length: LANES }, () => Array.from({ length: MAX }, blank));
  const S = MF.Seq = {
    data, onChange: null,
    len: () => [16, 32, 64][P.get('seq.length') || 0],
    abs: s => (P.get('seq.page') || 0) * 16 + s,
    step: (l, s) => data[l][s],
    changed(l) { this.onChange && this.onChange(); Bridge.send(l == null ? { type: 'seq', lanes: data } : { type: 'seq', lane: l, steps: data[l] }); },
    getField(l, s, f) { const st = data[l][s]; return [st.vel, st.prob, st.ratch, st.pitch, st.mod][f]; },
    setField(l, s, f, v) { const st = data[l][s]; st[['vel', 'prob', 'ratch', 'pitch', 'mod'][f]] = f === 2 ? Math.round(v * 3) / 3 : v; this.changed(l); },
    clear(l) { data[l].forEach((s, i) => data[l][i] = blank()); this.changed(l); },
    euclid(l, k, rot) { const n = this.len(); k = Math.min(k, n);
      for (let i = 0; i < n; i++) { const j = (i - rot % n + n) % n; data[l][i].on = Math.floor(j * k / n) !== Math.floor((j - 1) * k / n) || (j === 0 && k > 0); }
      this.changed(l); },
    randomLane(l) { const r = MF.rng(P.get('gen.seed') * 31 + l); const n = this.len(); for (let i = 0; i < n; i++) { data[l][i].on = r() < .3; data[l][i].vel = .5 + r() * .5; } this.changed(l); },
    mutate(amt) { const r = MF.rng(Date.now() & 0xffff); const n = this.len(); for (let l = 0; l < LANES; l++) for (let i = 0; i < n; i++) if (r() < amt) data[l][i].on = !data[l][i].on; this.changed(null); },
    /* Proceduralni generator — isti seed + isti parametri = isti pattern */
    generate() {
      const r = MF.rng(P.get('gen.seed')), n = this.len();
      const dens = P.get('gen.density'), cx = P.get('gen.complex'), rn = P.get('gen.random'), rep = P.get('gen.repeat'), style = P.get('gen.style');
      const base = [[1, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0], [0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1], [1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 1], [0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0],
        [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0], [0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0], [1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 0], [0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 1, 0, 0, 0]];
      for (let l = 0; l < LANES; l++) {
        const period = style === 5 ? [16, 12, 10, 7, 9, 5, 11, 13][l] : style === 3 ? [16, 15, 13, 11, 14, 9, 7, 12][l] : 16;
        const motif = Array.from({ length: period }, (_, i) => {
          const b = base[l][i % 16], p = b ? .75 + dens * .25 : dens * (.08 + cx * .35);
          return r() < (style === 4 ? p * .4 : style === 1 ? p * (1 + rn) : p);
        });
        for (let i = 0; i < n; i++) {
          const st = data[l][i], varied = r() < (1 - rep) * .4;
          st.on = varied ? r() < dens * .4 : motif[i % period];
          st.vel = .55 + r() * .45 * (1 - rep * .5); st.acc = st.on && r() < cx * .25; st.prob = 1 - r() * rn * .6;
          st.ratch = style === 1 && r() < cx * .5 ? Math.round(r() * 3) / 3 : 0; st.pitch = .5 + (r() - .5) * P.get('gen.instab'); st.mod = r() * rn;
        }
      }
      this.changed(null);
    }
  };
  Bridge.on('seq', m => { if (m.lane != null && m.steps) data[m.lane] = m.steps; S.onChange && S.onChange(); });
})();
