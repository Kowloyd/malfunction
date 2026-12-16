/* =====================================================================
   MALFUNCTION GUI — CORE
   Params registry  ·  Host bridge  ·  DOM helper  ·  seeded RNG
   Nezavisno od bilo kog frameworka. Radi u browseru, JUCE 8 WebView,
   WKWebView (macOS), WebView2 (Windows) i WebKitGTK (Linux).
   ===================================================================== */
window.MF = window.MF || {};

/* ---------------------------------------------------------------------
   PARAMS — jedini izvor istine za sve kontrole.
   Svaka kontrola se veže na ID. ID-jevi su identični onima u C++
   AudioProcessorValueTreeState (APVTS) → 1:1 mapiranje.
   --------------------------------------------------------------------- */
MF.Params = (() => {
  const defs = new Map(), vals = new Map(), subs = new Map(), any = new Set();

  function def(id, o = {}) {
    if (defs.has(id)) return defs.get(id);
    const d = Object.assign({ id, min: 0, max: 1, def: 0, step: 0, unit: '', skew: 'lin', fmt: null, choices: null, label: id }, o);
    if (d.choices) { d.min = 0; d.max = d.choices.length - 1; d.step = 1; }
    if (d.bool) { d.min = 0; d.max = 1; d.step = 1; }
    defs.set(id, d); vals.set(id, d.def);
    return d;
  }
  const get = id => vals.get(id);
  const info = id => defs.get(id);

  function clamp(d, v) {
    v = Math.min(d.max, Math.max(d.min, v));
    if (d.step) v = Math.round((v - d.min) / d.step) * d.step + d.min;
    return v;
  }
  function set(id, v, src = 'ui') {
    const d = defs.get(id); if (!d) return;
    v = clamp(d, +v);
    if (vals.get(id) === v) return;
    vals.set(id, v);
    (subs.get(id) || []).forEach(f => f(v, src));
    any.forEach(f => f(id, v, src));
  }
  function norm(id, v = vals.get(id)) {
    const d = defs.get(id);
    if (d.skew === 'log') return Math.log(v / d.min) / Math.log(d.max / d.min);
    return (v - d.min) / (d.max - d.min);
  }
  function fromNorm(id, n) {
    const d = defs.get(id); n = Math.min(1, Math.max(0, n));
    if (d.skew === 'log') return d.min * Math.pow(d.max / d.min, n);
    return d.min + n * (d.max - d.min);
  }
  function format(id, v = vals.get(id)) {
    const d = defs.get(id); if (!d) return '';
    if (d.fmt) return d.fmt(v);
    if (d.choices) return d.choices[v];
    if (d.bool) return v ? 'ON' : 'OFF';
    if (d.unit === '%') return Math.round(v * 100) + '%';
    if (d.unit === 'Hz') return v >= 1000 ? (v / 1000).toFixed(v >= 10000 ? 1 : 2) + 'k' : v.toFixed(v < 10 ? 2 : 0) + 'Hz';
    if (d.unit === 'ms') return v >= 1000 ? (v / 1000).toFixed(2) + 's' : v.toFixed(v < 10 ? 1 : 0) + 'ms';
    if (d.unit === 'dB') return (v > 0 ? '+' : '') + v.toFixed(1) + 'dB';
    if (d.unit === 'st') return (v > 0 ? '+' : '') + v.toFixed(d.step >= 1 ? 0 : 2) + 'st';
    if (d.unit === 'bi') return (v > 0 ? '+' : '') + Math.round(v * 100);
    if (d.step >= 1) return String(Math.round(v)) + (d.unit ? ' ' + d.unit : '');
    return v.toFixed(2) + (d.unit ? ' ' + d.unit : '');
  }
  const on = (id, f) => { if (!subs.has(id)) subs.set(id, []); subs.get(id).push(f); };
  const onAny = f => any.add(f);
  const snapshot = () => Object.fromEntries(vals);
  const restore = (o, src = 'state') => Object.entries(o).forEach(([k, v]) => set(k, v, src));
  const list = () => [...defs.values()];
  const reset = id => set(id, defs.get(id).def);
  return { def, get, set, info, norm, fromNorm, format, on, onAny, snapshot, restore, list, reset };
})();

/* ---------------------------------------------------------------------
   BRIDGE — komunikacija sa hostom (C++).
   UI → host :  {type:'param', id, value} · {type:'gesture', id, begin}
                {type:'seq', ...} · {type:'action', name, ...}
   host → UI :  MF.Bridge.receive({type:'param'|'meter'|'transport'|
                'presetList'|'state'|'cpu', ...})
   --------------------------------------------------------------------- */
MF.Bridge = (() => {
  const handlers = {};
  const transport = (() => {
    const J = window.__JUCE__;
    if (J && J.backend && J.backend.emitEvent) {
      J.backend.addEventListener('mf.toUI', m => receive(m));
      return { name: 'JUCE', send: m => J.backend.emitEvent('mf.toHost', m) };
    }
    if (window.webkit && window.webkit.messageHandlers && window.webkit.messageHandlers.mf)
      return { name: 'WKWebView', send: m => window.webkit.messageHandlers.mf.postMessage(m) };
    if (window.chrome && window.chrome.webview) {
      window.chrome.webview.addEventListener('message', e => receive(e.data));
      return { name: 'WebView2', send: m => window.chrome.webview.postMessage(m) };
    }
    return { name: 'PREVIEW', send: () => {} };
  })();

  function send(msg) { try { transport.send(msg); } catch (e) { console.warn('bridge', e); } }
  function receive(msg) {
    if (typeof msg === 'string') { try { msg = JSON.parse(msg); } catch (e) { return; } }
    if (!msg || !msg.type) return;
    if (msg.type === 'param') MF.Params.set(msg.id, msg.value, 'host');
    if (msg.type === 'state') MF.Params.restore(msg.values, 'host');
    (handlers[msg.type] || []).forEach(f => f(msg));
  }
  const on = (type, f) => (handlers[type] = handlers[type] || []).push(f);
  const gesture = (id, begin) => send({ type: 'gesture', id, begin });

  MF.Params.onAny((id, value, src) => { if (src !== 'host') send({ type: 'param', id, value }); });
  window.MF_fromHost = receive;        // globalni ulaz za evaluateJavascript()
  return { send, receive, on, gesture, get mode() { return transport.name; } };
})();

/* ---------------------------------------------------------------------
   DOM helper
   --------------------------------------------------------------------- */
MF.el = function el(tag, cls, attrs, kids) {
  const e = document.createElement(tag);
  if (cls) e.className = cls;
  if (attrs) for (const [k, v] of Object.entries(attrs)) {
    if (k === 'style') { if (v && typeof v === 'object') for (const [sk, sv] of Object.entries(v)) sk.startsWith('--') ? e.style.setProperty(sk, sv) : (e.style[sk] = sv); }
    else if (k.startsWith('on')) e.addEventListener(k.slice(2), v);
    else if (k === 'text') e.textContent = v;
    else if (k === 'html') e.innerHTML = v;
    else e.setAttribute(k, v);
  }
  (Array.isArray(kids) ? kids : kids != null ? [kids] : []).forEach(c => c != null && e.append(c));
  return e;
};
MF.svg = function svg(tag, attrs, kids) {
  const e = document.createElementNS('http://www.w3.org/2000/svg', tag);
  for (const [k, v] of Object.entries(attrs || {})) e.setAttribute(k, v);
  (kids || []).forEach(c => e.append(c));
  return e;
};

/* Deterministički PRNG — isti seed = isti pattern (spec 7.3, 8) */
MF.rng = function mulberry32(a) {
  return function () { a |= 0; a = a + 0x6D2B79F5 | 0; let t = Math.imul(a ^ a >>> 15, 1 | a);
    t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
};

/* Bezbjedan localStorage (može biti nedostupan u nekim hostovima) */
MF.store = {
  get(k, d) { try { const v = localStorage.getItem('mf.' + k); return v == null ? d : JSON.parse(v); } catch (e) { return d; } },
  set(k, v) { try { localStorage.setItem('mf.' + k, JSON.stringify(v)); } catch (e) {} }
};
