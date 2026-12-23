#!/usr/bin/env python3
"""Generiše C++ tabelu parametara iz liste koju izvozi GUI.

    python3 tools/gen_params.py          # piše source/app/ParamTable.inc i ParamIds.h
    python3 tools/gen_params.py --check  # CI: greška ako generisani fajlovi nisu ažurni

Pravila (ARCHITECTURE.md 1.5):
  * UI_ONLY   — samo stanje prikaza, ne ide u plugin
  * STATE     — čuva se u presetu/projektu, NIJE automatizovano u hostu
  * AUTOMATE  — APVTS parametar, vidljiv hostu
FX slotovi dobijaju fiksni skup fx.N.p0..p11 (skup parametara hosta se ne mijenja kad se promijeni efekat).
"""
import json, re, sys, pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = ROOT / 'source/app/params.gui.json'
OUT_TABLE = ROOT / 'source/app/ParamTable.inc'
OUT_IDS = ROOT / 'source/app/ParamIds.h'
OUT_INDEX = ROOT / 'source/dsp/params/ParamIndex.h'
FX_SLOTS, FX_PARAMS = 8, 12

UI_ONLY = [r'^preset\.', r'^main\.timebase$', r'^rhy\.lane$', r'^seq\.page$', r'^seq\.edit$', r'^lfo\.sel$', r'^env\.sel$',
           r'^midi\.learn$', r'^euc\.', r'^fx\.\d+\.(chestitka|prostor|future)\.\d+$']
STATE = [r'^mm\.\d+\.(src|dst|pol|on)$', r'\.seed$', r'^drum\.\d+\.model$', r'^trig\.', r'^midi\.(ch|zone|mpe)$', r'^perf\.',
         r'^dsp\.', r'^voice\.(poly|mode|unison|steal)$', r'^gen\.', r'^seq\.(length|res|poly)$', r'^e2\.(maxGrains|buf|src)$',
         r'^fx\.\d+\.(type|route)$', r'^rt\.fxMode$', r'^power$']

TOKENS = {
    'e1': 'E1', 'e2': 'E2', 'e3': 'E3', 'e4': 'E4', 'flt': 'Filter', 'cut': 'Cutoff', 'res': 'Resonance', 'osc': 'Osc',
    'oscA': 'Osc A', 'oscB': 'Osc B', 'oct': 'Octave', 'pw': 'PW', 'env': 'Env', 'fenv': 'Filter Env', 'amp': 'Amp Env',
    'a': 'Attack', 'd': 'Decay', 's': 'Sustain', 'r': 'Release', 'mfx': 'FX', 'comp': 'Comp', 'thr': 'Threshold', 'att': 'Attack',
    'rel': 'Release', 'make': 'Makeup', 'eq': 'EQ', 'lo': 'Low', 'hi': 'High', 'loF': 'Low Freq', 'midF': 'Mid Freq', 'hiF': 'High Freq',
    'sat': 'Saturation', 'dly': 'Delay', 'fb': 'Feedback', 'rev': 'Reverb', 'pre': 'Predelay', 'mm': 'Mod', 'amt': 'Amount',
    'macro': 'Macro', 'drum': 'Drum', 'rmod': 'Rhythm Mod', 'rt': 'Route', 'mix': 'Mix', 'lfo': 'LFO', 'rnd': 'Random',
    'fx': 'Rack', 'cal': 'Calib', 'instab': 'Instability', 'vel': 'Velocity', 'key': 'Key Track', 'hp': 'HP Cutoff',
    'selfosc': 'Self-Osc', 'uDetune': 'Unison Detune', 'uSpread': 'Unison Spread', 'pbRange': 'Pitch Bend Range',
    'penv': 'Pitch Env', 'trans': 'Transient', 'pos': 'Position', 'frag': 'Fragment', 'out': 'Output', 'safe': 'Safety',
}
NAMES = ['KICK', 'SNARE', 'HAT', 'CLAP', 'TOM', 'METAL', 'INDUS', 'GLITCH']

def label(pid):
    parts = pid.split('.')
    out = []
    for i, p in enumerate(parts):
        if re.fullmatch(r'p\d+', p):
            out.append('P' + str(int(p[1:]) + 1))
        elif p.isdigit():
            n = int(p)
            out.append(NAMES[n] if parts[0] == 'drum' and i == 1 else str(n + 1))
        else:
            out.append(TOKENS.get(p, p[:1].upper() + p[1:]))
    return ' '.join(out)

def scope(pid):
    if any(re.search(r, pid) for r in UI_ONLY): return 'UiOnly'
    if any(re.search(r, pid) for r in STATE): return 'State'
    return 'Automate'

def num(v):
    s = repr(float(v))
    return s + 'f' if ('.' in s or 'e' in s) else s + '.0f'

def build():
    src = json.loads(SRC.read_text(encoding='utf-8'))
    params = []
    for p in src:
        sc = scope(p['id'])
        if sc == 'UiOnly': continue
        params.append(dict(p, scope=sc))
    have = {p['id'] for p in params}
    for n in range(FX_SLOTS):
        for k in range(FX_PARAMS):
            if f'fx.{n}.p{k}' in have: continue
            params.append(dict(id=f'fx.{n}.p{k}', min=0, max=1, def_=.5, step=0, unit='%', skew='lin', bool=False, choices=None, scope='Automate'))
    rows, ids = [], []
    for p in sorted(params, key=lambda q: q['id']):
        kind = 'Bool' if p['bool'] else 'Choice' if p['choices'] else 'Float'
        dflt = p.get('def', p.get('def_', 0))
        choices = '|'.join(p['choices']) if p['choices'] else ''
        rows.append(f'MF_PARAM({kind}, {p["scope"]}, "{p["id"]}", "{label(p["id"])}", {num(p["min"])}, {num(p["max"])}, {num(dflt)}, '
                    f'{num(p["step"])}, {"Log" if p["skew"] == "log" else "Lin"}, "{p["unit"]}", "{choices}")')
        ids.append(p['id'])
    hdr = '// GENERISANO alatom tools/gen_params.py iz source/app/params.gui.json — NE MIJENJAJ RUČNO.\n'
    n_auto = sum(1 for p in params if p['scope'] == 'Automate')
    table = (hdr + f'// {len(params)} parametara: {n_auto} automatizovanih, {len(params) - n_auto} state.\n'
             '// MF_PARAM(kind, scope, id, label, min, max, default, step, skew, unit, choices)\n' + '\n'.join(rows) + '\n')
    def cname(i): return re.sub(r'[^A-Za-z0-9]', '_', i)
    idh = (hdr + '#pragma once\n\nnamespace mf::pid\n{\n' + ''.join(f'    inline constexpr const char* {cname(i)} = "{i}";\n' for i in ids)
           + f'    inline constexpr int count = {len(ids)};\n    inline constexpr int automatableCount = {n_auto};\n}} // namespace mf::pid\n')
    metas = []
    for p in sorted(params, key=lambda q: q['id']):
        dflt = p.get('def', p.get('def_', 0))
        metas.append(f'        {{ {num(p["min"])}, {num(p["max"])}, {num(dflt)}, {"true" if p["skew"] == "log" else "false"} }}, // {p["id"]}')
    idx = (hdr + '// Indeksi parametara za mf_dsp (bez JUCE-a). Redoslijed = ParamTable.inc.\n#pragma once\n\nnamespace mf::dsp::pi\n{\n'
           'enum Id : int\n{\n' + ''.join(f'    {cname(i)},\n' for i in ids) + '    kCount\n};\n\n'
           'struct Meta { float min, max, def; bool log; };\n\n'
           'inline constexpr Meta meta[kCount] = {\n' + '\n'.join(metas) + '\n};\n} // namespace mf::dsp::pi\n')
    return table, idh, idx, len(params), n_auto

if __name__ == '__main__':
    table, idh, idx, total, auto = build()
    if '--check' in sys.argv:
        ok = all(f.exists() and f.read_text(encoding='utf-8') == t for f, t in ((OUT_TABLE, table), (OUT_IDS, idh), (OUT_INDEX, idx)))
        print('param tabela ažurna' if ok else 'param tabela NIJE ažurna — pokreni tools/gen_params.py')
        sys.exit(0 if ok else 1)
    OUT_TABLE.write_text(table, encoding='utf-8'); OUT_IDS.write_text(idh, encoding='utf-8')
    OUT_INDEX.parent.mkdir(parents=True, exist_ok=True); OUT_INDEX.write_text(idx, encoding='utf-8')
    print(f'{total} parametara ({auto} automatizovanih) → {OUT_TABLE.name}, {OUT_IDS.name}')
