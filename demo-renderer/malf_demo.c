/* =====================================================================
   MALFUNCTION — OFFLINE DEMO RENDERER (prototip DSP-a)
   Jedan C fajl, bez zavisnosti. Renderuje demo preset u WAV (float 32, 48 kHz).
   Ovo NIJE finalni JUCE engine — to je skica algoritama iz specifikacije:
   nestabilni VA (PolyBLEP + ladder), granular iz internog bafera,
   digital corrupt, bounded feedback, 100 % sintetizovani bubnjevi,
   sekvencer i STATE ENGINE automatizacija.
   build:  gcc -O3 -march=native -ffast-math malf_demo.c -o malf_demo -lm
   run:    ./malf_demo <preset 1-6> out.wav
   ===================================================================== */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#define SR 48000.0f
#define PI 3.14159265f
#define TAU 6.28318531f
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float mtof(float n) { return 440.f * powf(2.f, (n - 69.f) / 12.f); }

/* ---------------- deterministički RNG ------------------------------ */
static uint32_t rs = 0x9E3779B9u;
static inline uint32_t xr(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static inline float frand(void) { return (xr() >> 8) * (1.f / 16777216.f); }
static inline float brand(void) { return frand() * 2.f - 1.f; }

/* ---------------- osnovni blokovi ---------------------------------- */
static inline float blep(float t, float dt) {
  if (t < dt) { t /= dt; return t + t - t * t - 1.f; }
  if (t > 1.f - dt) { t = (t - 1.f) / dt; return t * t + t + t + 1.f; }
  return 0.f;
}
static float osc(int w, float ph, float dt, float pw) {
  switch (w) {
    case 0: return 2.f * ph - 1.f - blep(ph, dt);                                   /* SAW */
    case 1: { float y = ph < pw ? 1.f : -1.f; float p2 = ph - pw; if (p2 < 0) p2 += 1.f;
              return y + blep(ph, dt) - blep(p2, dt); }                              /* SQR/PULSE */
    case 2: return 1.f - 4.f * fabsf(ph - .5f);                                       /* TRI */
    default: return sinf(ph * TAU);                                                   /* SIN */
  }
}
/* Drift generator: glatki slučajni hod (oscillator instability / voltage drift) */
typedef struct { float v, tgt, cnt; } Drift;
static inline float drift(Drift *d, float rateHz) {
  if ((d->cnt -= rateHz / SR) <= 0.f) { d->cnt = 1.f; d->tgt = brand(); }
  d->v += (d->tgt - d->v) * (rateHz * 2.f / SR);
  return d->v;
}
/* Nelinearni ladder (TPT, tanh na ulazu) */
typedef struct { float s[4]; } Ladder;
static float ladder(Ladder *f, float x, float fc, float res, float drive) {
  fc = clampf(fc, 20.f, SR * .45f);
  float g = tanf(PI * fc / SR), G = g / (1.f + g), k = res * 3.9f;
  float u = tanhf(x * (1.f + drive * 3.f) - k * f->s[3]);
  for (int i = 0; i < 4; i++) { float v = (u - f->s[i]) * G; float y = v + f->s[i]; f->s[i] = y + v; u = y; }
  return u;
}
/* State-variable filter (TPT) */
typedef struct { float ic1, ic2; } Svf;
static void svf(Svf *f, float x, float fc, float q, float *lp, float *bp, float *hp) {
  fc = clampf(fc, 10.f, SR * .45f);
  float g = tanf(PI * fc / SR), k = 1.f / q, a1 = 1.f / (1.f + g * (g + k)), a2 = g * a1, a3 = g * a2;
  float v3 = x - f->ic2, v1 = a1 * f->ic1 + a2 * v3, v2 = f->ic2 + a2 * f->ic1 + a3 * v3;
  f->ic1 = 2.f * v1 - f->ic1; f->ic2 = 2.f * v2 - f->ic2;
  *lp = v2; *bp = v1; *hp = x - k * v1 - v2;
}
typedef struct { float x1, y1; } Dc;
static inline float dcb(Dc *d, float x) { float y = x - d->x1 + .9975f * d->y1; d->x1 = x; d->y1 = y; return y; }

/* ADSR */
typedef struct { float a, d, s, r, v; int st; } Env;
static float env(Env *e, int gate) {
  if (gate && e->st == 0) e->st = 1;
  if (!gate && e->st && e->st < 4) e->st = 4;
  switch (e->st) {
    case 1: e->v += 1.f / (e->a * SR + 1.f); if (e->v >= 1.f) { e->v = 1.f; e->st = 2; } break;
    case 2: e->v = e->s + (e->v - e->s) * expf(-1.f / (e->d * SR + 1.f)); break;
    case 4: e->v *= expf(-1.f / (e->r * SR + 1.f)); if (e->v < 1e-5f) { e->v = 0; e->st = 5; } break;
  }
  return e->v;
}

/* ---------------- PRESET parametri (podskup GUI parametara) -------- */
typedef struct {
  int w1, w2; float detune, oct2, mix2, sub, noise, pw, pwm;
  float cut, res, drive, fenv, sat;
  float A, D, S, R, fA, fD, fS, fR;
  float driftC, instab, aging;          /* E1 nonlinear */
  float glide;
  /* E2 granular */
  float gMix, gSize, gDens, gPos, gScat, gPitch, gRev, gFreeze, gSpread;
  /* E3 corrupt */
  float bits, srate, drop, glitch, fold, cMix;
  /* E4 feedback */
  float fbAmt, fbTime, fbColor, fbMod, fbMix;
  /* master */
  float rvMix, rvSize, gain, width;
  /* rhythm */
  float bpm, swing, drumGain;
  /* v2 */
  float fenvVel, wow, hiss, rmsDb; int mono, drumsFx;
} Preset;
static Preset P;

/* ---------------- VOICES ------------------------------------------- */
#define NV 16
typedef struct {
  int on, gate, note; float freq, target, vel, ph1, ph2, ph3, pan, age;
  Env ae, fe; Ladder lf; Drift d1, d2, d3;
} Voice;
static Voice V[NV];

static float gWow = 0;   /* tape wow/flutter, -1..1 */
static void noteOn(int n, float vel) {
  if (P.mono && V[0].on && V[0].gate) { V[0].note = n; V[0].target = mtof(n); V[0].vel = vel; return; }  /* legato slide */
  int k = -1; float oldest = -1;
  if (P.mono) k = 0; else
  for (int i = 0; i < NV; i++) if (!V[i].on) { k = i; break; }
  if (k < 0 && !P.mono) for (int i = 0; i < NV; i++) if (V[i].age > oldest) { oldest = V[i].age; k = i; }
  Voice *v = &V[k]; float prev = v->freq;
  memset(v, 0, sizeof *v);
  v->on = 1; v->gate = 1; v->note = n; v->vel = vel; v->target = mtof(n);
  v->freq = (P.glide > 0 && prev > 0) ? prev : v->target;
  v->ph1 = frand(); v->ph2 = frand(); v->ph3 = frand(); v->pan = brand() * .35f;
  v->ae = (Env){ P.A, P.D, P.S, P.R, 0, 0 }; v->fe = (Env){ P.fA, P.fD, P.fS, P.fR, 0, 0 };
}
static void noteOff(int n) { for (int i = 0; i < NV; i++) if (V[i].on && V[i].note == n && V[i].gate) V[i].gate = 0; }

static void voices(float *L, float *R) {
  float l = 0, r = 0;
  for (int i = 0; i < NV; i++) {
    Voice *v = &V[i]; if (!v->on) continue;
    v->age += 1.f / SR;
    if (P.glide > 0) v->freq += (v->target - v->freq) * (1.f / (P.glide * SR + 1.f)); else v->freq = v->target;
    float dr = drift(&v->d1, .6f) * P.driftC + drift(&v->d3, 9.f) * P.instab * 6.f + gWow * P.wow;
    float f1 = v->freq * powf(2.f, dr / 1200.f);
    float f2 = v->freq * powf(2.f, (P.detune + P.oct2 * 1200.f + drift(&v->d2, .45f) * P.driftC + gWow * P.wow) / 1200.f);
    float dt1 = f1 / SR, dt2 = f2 / SR;
    float pw = clampf(P.pw + P.pwm * sinf(v->age * 1.3f + i), .05f, .95f);
    float s = osc(P.w1, v->ph1, dt1, pw) + P.mix2 * osc(P.w2, v->ph2, dt2, pw)
            + P.sub * sinf(v->ph3 * TAU) + P.noise * brand();
    v->ph1 += dt1; if (v->ph1 >= 1) v->ph1 -= 1; v->ph2 += dt2; if (v->ph2 >= 1) v->ph2 -= 1;
    v->ph3 += dt1 * .5f; if (v->ph3 >= 1) v->ph3 -= 1;
    float a = env(&v->ae, v->gate), fe = env(&v->fe, v->gate);
    float fc = P.cut * powf(2.f, fe * P.fenv * 6.f * (1.f + P.fenvVel * (v->vel - .7f)) + P.aging * drift(&v->d3, .2f));
    float y = ladder(&v->lf, s * .5f, fc, P.res, P.drive);
    y = tanhf(y * (1.f + P.sat * 4.f)) / (1.f + P.sat);
    y *= a * v->vel;
    if (v->ae.st == 5) v->on = 0;
    l += y * (1.f - v->pan); r += y * (1.f + v->pan);
  }
  *L = l * .35f; *R = r * .35f;
}

/* ---------------- E2 GRANULAR (interni bafer, bez sampleova) ------- */
#define GB (int)(SR * 4)
static float gbuf[(int)(48000 * 4)]; static int gw = 0;
typedef struct { int on; float pos, inc, len, age, pan; } Grain;
#define NG 96
static Grain G[NG]; static float gAcc = 0;
static void granular(float in, float *L, float *R) {
  if (P.gFreeze < .5f) { gbuf[gw] = in; gw = (gw + 1) % GB; }
  gAcc += P.gDens / SR;
  while (gAcc >= 1.f) {
    gAcc -= 1.f;
    for (int i = 0; i < NG; i++) if (!G[i].on) {
      Grain *g = &G[i]; g->on = 1; g->age = 0; g->len = P.gSize * SR * (.6f + .8f * frand());
      float back = (P.gPos * 2.5f + P.gScat * frand() * 1.2f) * SR + g->len + 64;
      g->pos = fmodf(gw - back + GB * 4, GB);
      static const float iv[] = { 0, 0, 12, -12, 7, 19, 5 };
      float semi = P.gPitch > 0 ? iv[xr() % 7] * P.gPitch + brand() * .08f : 0;
      g->inc = powf(2.f, semi / 12.f) * (frand() < P.gRev ? -1.f : 1.f);
      g->pan = brand() * P.gSpread; break;
    }
  }
  float l = 0, r = 0;
  for (int i = 0; i < NG; i++) {
    Grain *g = &G[i]; if (!g->on) continue;
    float w = .5f - .5f * cosf(TAU * g->age / g->len);
    int i0 = (int)g->pos; float fr = g->pos - i0;
    float s = gbuf[i0 % GB] * (1 - fr) + gbuf[(i0 + 1) % GB] * fr;
    s *= w; l += s * (1 - g->pan); r += s * (1 + g->pan);
    g->pos += g->inc; if (g->pos < 0) g->pos += GB; if (g->pos >= GB) g->pos -= GB;
    if (++g->age >= g->len) g->on = 0;
  }
  float n = .18f + 2.2f / sqrtf(P.gDens * P.gSize + 1.f);
  *L = l * n; *R = r * n;
}

/* ---------------- E3 DIGITAL CORRUPT ------------------------------- */
#define SB 48000
static float stL[SB], stR[SB]; static int sw = 0, stutLen = 0, stutPos = 0, stutLeft = 0, stutStart = 0;
static float holdL, holdR, holdPh, dropG = 1, dropT = 1; static int dropCnt = 0;
static void corrupt(float *L, float *R) {
  float l = *L, r = *R, dl = l, dr = r;
  stL[sw] = l; stR[sw] = r; sw = (sw + 1) % SB;
  /* buffer glitch / stutter */
  if (!stutLeft && P.glitch > 0 && frand() < P.glitch * 6.f / SR) {
    stutLen = (int)(SR * (.02f + .1f * frand())); stutLeft = stutLen * (2 + xr() % 6); stutStart = (sw - stutLen + SB) % SB; stutPos = 0;
  }
  if (stutLeft) { int k = (stutStart + stutPos % stutLen) % SB; l = stL[k]; r = stR[k]; stutPos++; stutLeft--; }
  /* wavefold */
  if (P.fold > 0) { float g = 1.f + P.fold * 5.f; l = sinf(l * g * 1.5708f) * .8f; r = sinf(r * g * 1.5708f) * .8f; }
  /* sample-rate reduction */
  holdPh += P.srate / SR; if (holdPh >= 1.f) { holdPh -= 1.f; holdL = l; holdR = r; } l = holdL; r = holdR;
  /* bit depth */
  float q = powf(2.f, P.bits - 1.f); l = roundf(l * q) / q; r = roundf(r * q) / q;
  /* dropouts (data loss) */
  if (--dropCnt <= 0) { dropCnt = (int)(SR * (.03f + .08f * frand())); dropT = frand() < P.drop ? 0.f : 1.f; }
  dropG += (dropT - dropG) * .02f; l *= dropG; r *= dropG;
  *L = dl + (l - dl) * P.cMix; *R = dr + (r - dr) * P.cMix;
}

/* ---------------- E4 FEEDBACK (bounded) ---------------------------- */
#define FB 96000
static float fbL[FB], fbR[FB]; static int fw = 0; static float fbLp[2], fbHp[2]; static Dc fbDc[2]; static float fbPh = 0;
static float rdDelay(float *b, float d) { float p = fw - d; while (p < 0) p += FB; int i = (int)p; float f = p - i; return b[i % FB] * (1 - f) + b[(i + 1) % FB] * f; }
static void feedback(float *L, float *R) {
  fbPh += .23f / SR;
  float d = P.fbTime * SR * (1.f + P.fbMod * .35f * sinf(fbPh * TAU)), d2 = d * 1.13f;
  float yl = rdDelay(fbL, d), yr = rdDelay(fbR, d2);
  float c = clampf(.5f + P.fbColor * .45f, .02f, .98f);
  fbLp[0] += (yl - fbLp[0]) * c; fbLp[1] += (yr - fbLp[1]) * c;
  float ol = dcb(&fbDc[0], fbLp[0]), or_ = dcb(&fbDc[1], fbLp[1]);
  float amt = clampf(P.fbAmt, 0, .97f);
  fbL[fw] = tanhf(*L + amt * 1.05f * or_);       /* cross-feedback + tanh = ograničen nivo */
  fbR[fw] = tanhf(*R + amt * 1.05f * ol);
  fw = (fw + 1) % FB;
  *L += (ol * .7f) * P.fbMix; *R += (or_ * .7f) * P.fbMix;
  (void)fbHp;
}

/* ---------------- MASTER REVERB (FDN 4) ---------------------------- */
#define RVN 4
static float rvb[RVN][8192]; static int rvw[RVN], rvLen[RVN] = { 1931, 2797, 3511, 4253 }; static float rvLp[RVN];
static void reverb(float *L, float *R) {
  float o[RVN], in = (*L + *R) * .5f, g = .78f + P.rvSize * .19f;
  for (int i = 0; i < RVN; i++) { int len = (int)(rvLen[i] * (.6f + P.rvSize * .8f)); o[i] = rvb[i][(rvw[i] - len + 8192) % 8192]; rvLp[i] += (o[i] - rvLp[i]) * .45f; o[i] = rvLp[i]; }
  float h = (o[0] + o[1] + o[2] + o[3]) * .5f;
  for (int i = 0; i < RVN; i++) { rvb[i][rvw[i]] = in * .3f + (o[i] - h) * g; rvw[i] = (rvw[i] + 1) % 8192; }
  *L += (o[0] + o[2]) * P.rvMix * .6f; *R += (o[1] + o[3]) * P.rvMix * .6f;
}

/* ---------------- DRUM SYNTHESIS (bez sampleova) ------------------- */
enum { KICK, SNARE, HAT, OHAT, CLAP, TOM, METAL, INDUS, GLITCH, RISER, BOOM };
#define ND 40
typedef struct { int on, type; float t, vel, ph, ph2, p1, pan; Svf f1, f2; float comb[2400]; int cw; } Drum;
static Drum D[ND];
static void drumHit(int type, float vel, float p1) {
  for (int i = 0; i < ND; i++) if (!D[i].on) { Drum *d = &D[i]; memset(d, 0, sizeof *d); d->on = 1; d->type = type; d->vel = vel; d->p1 = p1;
    d->pan = type == HAT ? .25f : type == OHAT ? -.2f : type == METAL ? -.35f : type == GLITCH ? brand() * .6f : type == TOM ? .2f : 0; return; }
}
static void drums(float *L, float *R) {
  float l = 0, r = 0;
  for (int i = 0; i < ND; i++) {
    Drum *d = &D[i]; if (!d->on) continue;
    float t = d->t, y = 0, lp, bp, hp; d->t += 1.f / SR;
    switch (d->type) {
      case KICK: { float f = 46.f + 190.f * expf(-t / .035f); d->ph += f / SR; float a = expf(-t / .42f);
        y = sinf(d->ph * TAU) * a + (t < .003f ? brand() * .6f * (1 - t / .003f) : 0);
        y = tanhf(y * 2.4f) * .9f; if (t > 1.6f) d->on = 0; break; }
      case SNARE: { d->ph += (185.f + 60.f * expf(-t / .01f)) / SR; float tone = sinf(d->ph * TAU) * expf(-t / .05f);
        svf(&d->f1, brand(), 2200.f, .9f, &lp, &bp, &hp); y = tone * .6f + (bp * 1.6f + hp * .5f) * expf(-t / .16f);
        y = tanhf(y * 1.5f); if (t > .8f) d->on = 0; break; }
      case HAT: case OHAT: { static const float fr[6] = { 205.3f, 304.4f, 369.6f, 522.7f, 540.f, 800.f }; float s = 0;
        for (int k = 0; k < 6; k++) s += fmodf(t * fr[k] * 2.6f, 1.f) < .5f ? 1.f : -1.f;
        svf(&d->f1, s * .2f + brand() * .15f, 9500.f, 1.4f, &lp, &bp, &hp); svf(&d->f2, bp, 7000.f, .7f, &lp, &bp, &hp);
        float dec = d->type == HAT ? .045f : .32f; y = hp * 2.2f * expf(-t / dec); if (t > dec * 8) d->on = 0; break; }
      case CLAP: { float e = 0; for (int k = 0; k < 4; k++) { float tk = t - k * .011f; if (tk >= 0) e += expf(-tk / (k == 3 ? .17f : .007f)); }
        svf(&d->f1, brand(), 1300.f, 1.6f, &lp, &bp, &hp); y = bp * e * 1.8f; if (t > .9f) d->on = 0; break; }
      case TOM: { float f = d->p1 * (1.f + .7f * expf(-t / .05f)); d->ph += f / SR; y = sinf(d->ph * TAU) * expf(-t / .3f) * .9f; if (t > 1.2f) d->on = 0; break; }
      case METAL: { float fc = d->p1; d->ph2 += fc * 1.414f / SR; float idx = 4.f * expf(-t / .08f) + .6f;
        d->ph += (fc + idx * fc * sinf(d->ph2 * TAU)) / SR; float y2 = sinf((d->ph * 2.76f) * TAU) * .4f;
        y = (sinf(d->ph * TAU) + y2) * expf(-t / .55f) * .5f; y = tanhf(y * 1.6f); if (t > 3.f) d->on = 0; break; }
      case INDUS: { float in = t < .012f ? brand() : 0; int len = (int)(SR / d->p1); if (len > 2399) len = 2399;
        float c = d->comb[(d->cw - len + 2400) % 2400]; float o = tanhf(in + c * .93f); d->comb[d->cw] = o; d->cw = (d->cw + 1) % 2400;
        svf(&d->f1, o, 900.f, .8f, &lp, &bp, &hp); y = (lp * .8f + o * .4f) * expf(-t / .35f); if (t > 1.5f) d->on = 0; break; }
      case GLITCH: { int seg = (int)(t / .006f); uint32_t h = seg * 2654435761u ^ (uint32_t)(d->p1 * 1000);
        float f = 300.f + (h % 13) * 210.f; d->ph += f / SR; float s = fmodf(d->ph, 1.f) < .5f ? 1.f : -1.f;
        if (h % 5 == 0) s = 0;
        y = roundf(s * 3.f) / 3.f * expf(-t / .09f) * .55f; if (t > .4f) d->on = 0; break; }
      case RISER: { float u = t / d->p1; if (u >= 1.f) { d->on = 0; break; }
        svf(&d->f1, brand(), 250.f * powf(2.f, 5.2f * u), 3.5f, &lp, &bp, &hp);
        d->ph += 90.f * powf(2.f, 4.f * u) / SR;
        y = (bp * 1.6f + sinf(d->ph * TAU) * .35f) * u * u * u; break; }
      case BOOM: { float f = 27.f + 70.f * expf(-t / .22f); d->ph += f / SR;
        float n0 = t < .04f ? brand() * (1.f - t / .04f) : 0; svf(&d->f1, n0, 1200.f, .7f, &lp, &bp, &hp);
        y = tanhf(sinf(d->ph * TAU) * 2.6f) * expf(-t / 1.9f) + lp * .8f; if (t > 5.f) d->on = 0; break; }
    }
    y *= d->vel; l += y * (1 - d->pan); r += y * (1 + d->pan);
  }
  *L = l * P.drumGain; *R = r * P.drumGain;
}

/* ---------------- EVENTI (note + bubnjevi) ------------------------- */
typedef struct { double t; int kind, a; float b, c; } Ev;  /* kind 0=on 1=off 2=drum */
#define NE 20000
static Ev E[NE]; static int ne = 0, ei = 0;
static void ev(double t, int k, int a, float b, float c) { if (ne < NE) E[ne++] = (Ev){ t, k, a, b, c }; }
static void note(double t, double dur, int n, float vel) { ev(t, 0, n, vel, 0); ev(t + dur, 1, n, 0, 0); }
static int evcmp(const void *x, const void *y) { double a = ((Ev *)x)->t, b = ((Ev *)y)->t; return a < b ? -1 : a > b; }

/* step sekvencer: pattern string, 'x'=hit, 'X'=accent, 'r'=ratchet, '?'=50 % prob, '.'=pauza */
static void pattern(int type, const char *pat, double t0, int bars, float bpm, float swing, float vel, float p1) {
  double st = 60.0 / bpm / 4.0; int n = (int)strlen(pat);
  for (int b = 0; b < bars; b++) for (int i = 0; i < n; i++) {
    char c = pat[i]; if (c == '.') continue;
    double t = t0 + (b * n + i) * st + ((i & 1) ? swing * st : 0) + brand() * .002;
    float v = vel * (c == 'X' ? 1.f : .72f + frand() * .2f);
    if (c == '?' && frand() < .5f) continue;
    if (c == 'r') { for (int k = 0; k < 3; k++) ev(t + k * st / 3, 2, type, v * (1 - k * .2f), p1); }
    else ev(t, 2, type, v, p1);
  }
}

/* ---------------- PRESETI ------------------------------------------ */
static Preset base(void) {
  Preset p = { 0 };
  p.w1 = 0; p.w2 = 0; p.detune = 7; p.mix2 = .8f; p.pw = .5f; p.cut = 1800; p.res = .2f; p.fenv = .3f;
  p.A = .01f; p.D = .4f; p.S = .7f; p.R = .5f; p.fA = .005f; p.fD = .5f; p.fS = .2f; p.fR = .5f;
  p.driftC = 4; p.bits = 24; p.srate = SR; p.gSize = .08f; p.gDens = 20; p.gSpread = .6f;
  p.fbTime = .3f; p.fbColor = 0; p.rvMix = .25f; p.rvSize = .5f; p.gain = 1; p.bpm = 120; p.drumGain = .8f; p.rmsDb = -15;
  return p;
}
static int preset; static float dur;
static const char *NAMES[] = { "", "TESLA DRONE", "FERRIC BASS", "GLASS ORBIT", "BROKEN RELAY", "FOUNDRY 7U", "FEEDBACK MACHINE",
  "GLACIER", "ACID FOUNDRY", "SHATTERED SIGNAL", "IMPACT", "CRYSTAL KEYS", "BURNING TUBE", "DUSTY TAPE", "RITUAL METAL" };

static void setup(int id) {
  preset = id; P = base();
  switch (id) {
  case 1: { /* ANALOG UNSTABLE — spori akordi, jak drift, ladder sweep */
    dur = 22; P.w1 = 0; P.w2 = 0; P.detune = 11; P.mix2 = .9f; P.sub = .25f; P.res = .55f; P.drive = .25f; P.sat = .2f;
    P.A = 1.6f; P.D = 2; P.S = .8f; P.R = 3; P.fenv = .15f; P.fA = 2; P.fD = 3; P.driftC = 14; P.instab = .25f; P.aging = .35f;
    P.rvMix = .55f; P.rvSize = .9f; P.fbAmt = .35f; P.fbTime = .37f; P.fbMix = .25f; P.fbColor = -.5f;
    int ch[3][5] = { { 38, 45, 53, 60, 64 }, { 34, 41, 50, 57, 62 }, { 36, 43, 52, 55, 62 } };
    for (int c = 0; c < 3; c++) for (int k = 0; k < 5; k++) note(c * 6.5 + k * .09, 6.2, ch[c][k], .7f);
    break; }
  case 2: { /* INDUSTRIAL BASS — 16-step bas, saturacija, lagani bitcrush */
    dur = 17; P.bpm = 116; P.w1 = 1; P.w2 = 0; P.detune = -5; P.mix2 = .6f; P.sub = .7f; P.pw = .42f; P.pwm = .1f;
    P.cut = 240; P.res = .62f; P.drive = .5f; P.fenv = .95f; P.fA = .001f; P.fD = .16f; P.fS = 0; P.A = .002f; P.D = .25f; P.S = .6f; P.R = .08f;
    P.sat = .55f; P.driftC = 5; P.glide = .025f; P.bits = 10; P.srate = 24000; P.cMix = .35f; P.rvMix = .12f; P.drumGain = .75f;
    const int seq[16] = { 28, 0, 28, 40, 0, 28, 31, 0, 28, 0, 43, 28, 0, 35, 33, 31 };
    double st = 60.0 / P.bpm / 4; int bars = (int)(dur / (st * 16));
    for (int b = 0; b < bars; b++) for (int i = 0; i < 16; i++) if (seq[i]) note((b * 16 + i) * st, st * .8, seq[i] + (b % 4 == 3 && i > 11 ? 12 : 0), .8f + (i % 4 == 0) * .2f);
    pattern(KICK, "X...x...X...x..?", 0, bars, P.bpm, .04f, .95f, 0);
    pattern(HAT, ".x.x.xrx.x.x.x.X", 4 * 16 * st, bars - 4, P.bpm, .04f, .5f, 0);
    pattern(INDUS, "....X.......x...", 8 * 16 * st, bars - 8, P.bpm, .04f, .7f, 110);
    break; }
  case 3: { /* GRANULAR TEXTURE — mekani tonovi → interni bafer → oblak; freeze */
    dur = 22; P.w1 = 2; P.w2 = 3; P.detune = 3; P.mix2 = .8f; P.cut = 3200; P.res = .1f; P.A = .25f; P.D = 1.2f; P.S = .5f; P.R = 1.5f; P.fenv = .2f;
    P.driftC = 6; P.gMix = .85f; P.gSize = .16f; P.gDens = 34; P.gPos = .25f; P.gScat = .7f; P.gPitch = 1; P.gRev = .3f; P.gSpread = .9f;
    P.rvMix = .6f; P.rvSize = .85f; P.fbAmt = .3f; P.fbTime = .53f; P.fbMix = .2f; P.fbColor = -.3f;
    const int arp[8] = { 62, 69, 74, 76, 81, 76, 74, 69 };
    for (int i = 0; i < 40; i++) note(i * .36, .5, arp[i % 8] - (i >= 16 && i < 32 ? 2 : 0), .55f + .2f * frand());
    note(0, 14, 50, .35f); note(6, 8, 57, .3f);
    break; }
  case 4: { /* DIGITAL CORRUPTION — STATE ENGINE: NORMAL→UNSTABLE→DEGRADING→COLLAPSE→RECOVERY */
    dur = 24; P.bpm = 100; P.w1 = 1; P.w2 = 0; P.pw = .3f; P.pwm = .2f; P.detune = 6; P.mix2 = .5f; P.cut = 2200; P.res = .35f; P.fenv = .4f; P.fD = .3f;
    P.A = .005f; P.D = .3f; P.S = .6f; P.R = .25f; P.glide = .04f; P.cMix = 1; P.rvMix = .3f; P.fbAmt = .25f; P.fbTime = .45f; P.fbMix = .25f; P.drumGain = .55f;
    const int mel[16] = { 69, 72, 76, 74, 72, 69, 67, 69, 72, 76, 79, 77, 76, 74, 72, 74 };
    double st = 60.0 / P.bpm / 2; int n = (int)(dur / st) - 2;
    for (int i = 0; i < n; i++) note(i * st, st * .85, mel[i % 16] - 12 * (i % 32 >= 16), .75f);
    double bar = 60.0 / P.bpm * 4; int bars = (int)(dur / bar);
    pattern(KICK, "X.......x.....x.", 0, bars, P.bpm, 0, .8f, 0);
    pattern(HAT, "..x...x...x...x.", 0, bars, P.bpm, 0, .4f, 0);
    pattern(GLITCH, "...........?..?.", bar * 3, bars - 4, P.bpm, 0, .6f, 7);
    break; }
  case 5: { /* DRUMS & RHYTHMS — kompletan sintetizovan kit + polimetar + ratchet */
    dur = 16; P.bpm = 124; P.drumGain = 1; P.rvMix = .18f; P.rvSize = .4f; P.fbAmt = .4f; P.fbTime = 60.f / 124 * .75f; P.fbMix = .15f; P.fbColor = .3f;
    double bar = 60.0 / P.bpm * 4; int bars = (int)(dur / bar);
    pattern(KICK, "X..x..X...x.X...", 0, bars, P.bpm, .06f, 1, 0);
    pattern(SNARE, "....X.......X..?", bar, bars - 1, P.bpm, .06f, .85f, 0);
    pattern(HAT, "xxrxxx.xxxrxx.xX", 0, bars, P.bpm, .06f, .45f, 0);
    pattern(OHAT, "..x...x...x...x.", bar * 2, bars - 2, P.bpm, .06f, .35f, 0);
    pattern(CLAP, "....x.......x...", bar * 4, bars - 4, P.bpm, .06f, .6f, 0);
    pattern(METAL, "x..........x..", bar * 2, bars, P.bpm, 0, .45f, 330);       /* 14-step polimetar */
    pattern(INDUS, "..X.....?.X..", bar, bars, P.bpm, 0, .55f, 75);             /* 13-step */
    pattern(GLITCH, ".......?.....r.?", bar * 5, bars - 5, P.bpm, .06f, .5f, 3);
    pattern(TOM, "..........x.x.xX", bar * (bars - 1), 1, P.bpm, .06f, .8f, 110);
    break; }
  case 6: { /* FEEDBACK MACHINE — rijetke note u ograničenu povratnu spregu */
    dur = 20; P.w1 = 3; P.w2 = 2; P.mix2 = .5f; P.cut = 1500; P.res = .4f; P.A = .003f; P.D = .5f; P.S = 0; P.R = .4f; P.fenv = .6f; P.fD = .2f;
    P.fbAmt = .9f; P.fbTime = .118f; P.fbMod = .6f; P.fbMix = 1; P.fbColor = .2f; P.driftC = 8; P.rvMix = .35f; P.rvSize = .7f;
    P.fold = 0; P.cMix = 1; P.drumGain = .6f;
    const int nn[8] = { 57, 64, 60, 69, 55, 62, 67, 72 };
    for (int i = 0; i < 18; i++) note(i * 1.05 + (i % 3) * .17, .18, nn[i % 8], .8f);
    for (int i = 0; i < 6; i++) ev(2 + i * 2.6, 2, METAL, .4f, 220 + i * 37);
    break; }
  case 7: { /* GLACIER — ambient: spori sinusni akordi → rijedak granularni oblak, ogroman prostor */
    dur = 26; P.rmsDb = -18; P.w1 = 3; P.w2 = 2; P.detune = 5; P.mix2 = .6f; P.cut = 2200; P.res = .1f; P.fenv = .1f; P.fA = 4; P.fD = 4;
    P.A = 3.5f; P.D = 4; P.S = .8f; P.R = 6; P.driftC = 6;
    P.gMix = .9f; P.gSize = .45f; P.gDens = 14; P.gPos = .5f; P.gScat = 1; P.gPitch = 1; P.gRev = .25f; P.gSpread = 1;
    P.rvMix = .8f; P.rvSize = .97f; P.fbAmt = .3f; P.fbTime = .73f; P.fbMix = .25f; P.fbColor = -.6f;
    const int ch[3][6] = { { 48, 55, 62, 64, 71, 0 }, { 45, 52, 59, 64, 67, 0 }, { 41, 53, 57, 60, 64, 72 } };
    for (int c = 0; c < 3; c++) for (int k = 0; k < 6; k++) if (ch[c][k]) note(c * 8.0 + k * .35, 9.0, ch[c][k], .5f);
    break; }
  case 8: { /* ACID FOUNDRY — techno 134 BPM: mono acid bas sa slide-ovima i akcentima + kick/hat/clap */
    dur = 18; P.bpm = 134; P.w1 = 0; P.mix2 = 0; P.sub = .35f; P.cut = 160; P.res = .86f; P.drive = .55f;
    P.fenv = 1; P.fA = .001f; P.fD = .14f; P.fS = 0; P.fenvVel = 1.6f; P.A = .002f; P.D = .3f; P.S = .7f; P.R = .05f;
    P.sat = .45f; P.mono = 1; P.glide = .05f; P.driftC = 2; P.rvMix = .1f; P.drumGain = .9f;
    P.fbAmt = .35f; P.fbTime = 60.f / 134 * .75f; P.fbMix = .12f; P.fbColor = .2f;
    const int nt[16] = { 33, 33, 45, -1, 36, 33, 43, -1, 33, 40, 33, 45, 31, 33, 36, 38 };
    const int ac[16] = { 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 1 };
    const int sl[16] = { 0, 1, 0, 0, 1, 0, 0, 0, 0, 1, 1, 0, 1, 0, 1, 0 };
    double st = 60.0 / P.bpm / 4; int bars = (int)(dur / (st * 16));
    for (int b = 0; b < bars; b++) for (int i = 0; i < 16; i++) if (nt[i] > 0)
      note((b * 16 + i) * st, sl[i] ? st * 1.15 : st * .55, nt[i], ac[i] ? 1.f : .55f);
    double bar = st * 16;
    pattern(KICK, "X...X...X...X...", 0, bars, P.bpm, 0, 1, 0);
    pattern(OHAT, "..x...x...x...x.", bar, bars - 1, P.bpm, 0, .45f, 0);
    pattern(CLAP, "....X.......X...", bar * 2, bars - 2, P.bpm, 0, .6f, 0);
    pattern(HAT, "xxxxxxxxxxxxxxxx", bar * 4, bars - 4, P.bpm, 0, .28f, 0);
    pattern(INDUS, "...........X....", bar * 6, bars - 6, P.bpm, 0, .5f, 70);
    break; }
  case 9: { /* SHATTERED SIGNAL — glitch/IDM 92 BPM: isjeckani ritam, bitcrush i S/R se mijenjaju svakih pola takta */
    dur = 17; P.bpm = 92; P.w1 = 1; P.pw = .25f; P.pwm = .1f; P.w2 = 0; P.mix2 = .4f; P.cut = 2800; P.res = .3f;
    P.A = .001f; P.D = .12f; P.S = 0; P.R = .08f; P.fenv = .5f; P.fD = .08f; P.cMix = 1; P.glitch = 2.5f; P.drop = .15f;
    P.drumsFx = 1; P.drumGain = .85f; P.rvMix = .2f; P.fbAmt = .3f; P.fbTime = 60.f / 92 * .25f; P.fbMix = .2f;
    const int sc[7] = { 62, 65, 67, 69, 72, 74, 77 };
    double st = 60.0 / P.bpm / 4; int steps = (int)(dur / st) - 4, bars = steps / 16;
    for (int i = 0; i < steps; i++) if (frand() < .35f) note(i * st, st * (frand() < .2f ? 2 : .6), sc[xr() % 7] + (frand() < .25f ? 12 : 0), .6f + .4f * frand());
    pattern(KICK, "X..x.....X.r....", 0, bars, P.bpm, 0, .95f, 0);
    pattern(SNARE, "....X..?...X.X..", 0, bars, P.bpm, 0, .8f, 0);
    pattern(GLITCH, "?.r.?..r.?.?r..?", 0, bars, P.bpm, 0, .7f, 5);
    pattern(HAT, "x.xx.x.x?x.xx.rx", 0, bars, P.bpm, 0, .35f, 0);
    break; }
  case 10: { /* IMPACT — filmski dizajn zvuka: riser → sub BOOM + akord + feedback vrisak, dva puta */
    dur = 21; P.rmsDb = -21; P.w1 = 0; P.w2 = 0; P.detune = 14; P.mix2 = .9f; P.sub = .5f; P.cut = 900; P.res = .4f; P.fenv = .8f; P.fD = .8f;
    P.A = .005f; P.D = 3; P.S = .3f; P.R = 2.5f; P.sat = .6f; P.driftC = 10; P.drumsFx = 1; P.drumGain = 1;
    P.fbAmt = .8f; P.fbTime = .21f; P.fbMix = .6f; P.fbColor = .3f; P.rvMix = .55f; P.rvSize = .9f;
    ev(0, 2, RISER, .9f, 6); ev(6, 2, BOOM, 1, 0); ev(6, 2, METAL, .7f, 180);
    { const int c[4] = { 26, 33, 38, 45 }; for (int k = 0; k < 4; k++) note(6, 3.5, c[k], 1); }
    ev(9.5, 2, RISER, .8f, 4); ev(13.5, 2, BOOM, 1, 0); ev(13.5, 2, METAL, .7f, 140);
    { const int c[4] = { 24, 31, 36, 43 }; for (int k = 0; k < 4; k++) note(13.5, 3.5, c[k], 1); }
    note(17.2, 3.3, 26, .4f);
    break; }
  case 11: { /* CRYSTAL KEYS — MUSICAL mod: čist arpeggio A–F#m–D–E, 108 BPM, delay + reverb, bez korupcije */
    dur = 18; P.bpm = 108; P.w1 = 0; P.w2 = 2; P.detune = 6; P.mix2 = .7f; P.cut = 2600; P.res = .15f;
    P.A = .002f; P.D = .45f; P.S = .15f; P.R = .35f; P.fenv = .45f; P.fD = .25f; P.driftC = 1.5f; P.sat = .05f;
    P.rvMix = .35f; P.rvSize = .6f; P.fbAmt = .45f; P.fbTime = 60.f / 108 * .75f; P.fbMix = .3f; P.fbColor = -.2f; P.drumGain = .5f;
    const int ch[4][4] = { { 57, 61, 64, 69 }, { 54, 57, 61, 66 }, { 50, 54, 57, 62 }, { 52, 56, 59, 64 } };
    const int ord[8] = { 0, 1, 2, 3, 2, 1, 2, 3 };
    double st = 60.0 / P.bpm / 4, bar = st * 16; int bars = (int)(dur / bar);
    for (int b = 0; b < bars; b++) {
      const int *c = ch[b % 4];
      for (int i = 0; i < 16; i++) note(b * bar + i * st, st * .9, c[ord[i % 8]] + 12, .55f + .15f * (i % 4 == 0));
      note(b * bar, bar * .95, c[0] - 24, .7f);
    }
    pattern(KICK, "x.......x.......", 0, bars, P.bpm, 0, .45f, 0);
    pattern(HAT, "..x...x...x...x.", bar * 2, bars - 2, P.bpm, 0, .22f, 0);
    break; }
  case 12: { /* BURNING TUBE — harsh noise / power electronics: klaster + fold + feedback na granici */
    dur = 14; P.w1 = 0; P.w2 = 1; P.detune = 23; P.mix2 = 1; P.noise = .35f; P.cut = 700; P.res = .7f; P.drive = 1; P.sat = 1;
    P.A = .6f; P.D = 1; P.S = 1; P.R = 1.5f; P.driftC = 25; P.instab = .6f; P.cMix = 1; P.glitch = .6f;
    P.fbAmt = .93f; P.fbTime = .043f; P.fbMod = .8f; P.fbMix = .8f; P.fbColor = .5f; P.rvMix = .15f; P.drumsFx = 1; P.drumGain = .9f;
    const int c[4] = { 28, 29, 35, 40 }; for (int k = 0; k < 4; k++) note(k * .2, 13.4, c[k], .9f);
    for (double t = .8; t < 13; t += .9 + frand() * .9) ev(t, 2, INDUS, .8f, 55 + frand() * 35);
    break; }
  case 13: { /* DUSTY TAPE — lo-fi 78 BPM: jazz akordi, wow/flutter, šum trake, dropouti, mekan swing ritam */
    dur = 19; P.bpm = 78; P.w1 = 2; P.w2 = 3; P.detune = 3; P.mix2 = .9f; P.sub = .2f; P.cut = 1600; P.res = .1f;
    P.A = .004f; P.D = 1.4f; P.S = .25f; P.R = .6f; P.fenv = .25f; P.fD = .4f; P.wow = 14; P.hiss = .006f; P.driftC = 3;
    P.cMix = .6f; P.bits = 12; P.srate = 22050; P.drop = .06f; P.rvMix = .3f; P.rvSize = .5f; P.drumGain = .55f; P.swing = .14f; P.drumsFx = 1;
    const int ch[4][5] = { { 50, 53, 57, 60, 64 }, { 43, 53, 57, 59, 64 }, { 48, 52, 55, 59, 62 }, { 45, 55, 58, 61, 64 } };
    double bar = 60.0 / P.bpm * 4; int bars = (int)(dur / bar);
    for (int b = 0; b < bars; b++) for (int k = 0; k < 5; k++) note(b * bar + k * .022 + frand() * .01, bar * .9, ch[b % 4][k], .45f + .2f * frand());
    pattern(KICK, "X.....x...X.....", 0, bars, P.bpm, P.swing, .7f, 0);
    pattern(SNARE, "....x.......x...", 0, bars, P.bpm, P.swing, .45f, 0);
    pattern(HAT, "x.x.x.x.x.x.x.x?", 0, bars, P.bpm, P.swing, .25f, 0);
    break; }
  case 14: { /* RITUAL METAL — polimetrijske metalne perkusije (7 · 5 · 9 · 11 koraka) nad dubokim dronom */
    dur = 18; P.bpm = 100; P.w1 = 3; P.w2 = 2; P.mix2 = .5f; P.cut = 900; P.A = 2; P.S = 1; P.R = 2; P.driftC = 4;
    P.drumsFx = 1; P.drumGain = .85f; P.fbAmt = .55f; P.fbTime = 60.f / 100 / 3; P.fbMix = .25f; P.rvMix = .45f; P.rvSize = .8f;
    note(0, 17.5, 33, .45f); note(0, 17.5, 40, .35f);
    double st = 60.0 / P.bpm / 4;
#define REP(pat) ((int)(dur / (st * strlen(pat))))
    pattern(KICK, "X.......X.......", 0, REP("X.......X......."), P.bpm, 0, .8f, 0);
    pattern(TOM, "x..x.x.", 0, REP("x..x.x."), P.bpm, 0, .7f, 90);
    pattern(TOM, "x.x..", st * 2, REP("x.x.."), P.bpm, 0, .55f, 140);
    pattern(METAL, "x...x..", 0, REP("x...x.."), P.bpm, 0, .45f, 320);
    pattern(METAL, "..x..", 0, REP("..x.."), P.bpm, 0, .35f, 470);
    pattern(METAL, "x......x.", st * 4, REP("x......x."), P.bpm, 0, .4f, 233);
    pattern(INDUS, "x....x.....", 0, REP("x....x....."), P.bpm, 0, .5f, 60);
#undef REP
    break; }
  }
  qsort(E, ne, sizeof(Ev), evcmp);
}

/* Automatizacija (makroi + STATE ENGINE) — poziva se svakih 32 odbirka */
static const char *stateName = "NORMAL";
static void automate(float t) {
  float u = t / dur;
  switch (preset) {
  case 1: P.cut = 380.f * powf(2.f, 2.6f * (.5f - .5f * cosf(t * TAU * .045f))); P.instab = .2f + .3f * u; break;
  case 2: P.cut = 200.f + 900.f * u * u; P.res = .55f + .2f * sinf(t * .7f); P.bits = 10 - 3 * (u > .75f); break;
  case 3: P.gFreeze = (t > 13.f && t < 18.f) ? 1 : 0; P.gPos = .25f + .2f * sinf(t * .3f); P.gDens = 22 + 30 * u; P.gPitch = u > .4f ? 1 : .5f; break;
  case 4: {
    float k;
    if (t < 5) { stateName = "NORMAL"; k = 0; }
    else if (t < 10) { stateName = "UNSTABLE"; k = (t - 5) / 5 * .35f; }
    else if (t < 15) { stateName = "DEGRADING"; k = .35f + (t - 10) / 5 * .4f; }
    else if (t < 19) { stateName = "COLLAPSE"; k = .75f + (t - 15) / 4 * .25f; }
    else { stateName = "RECOVERY"; k = 1.f - clampf((t - 19) / 3.5f, 0, 1); }
    P.driftC = 3 + k * 45; P.instab = k * .8f;
    P.bits = 24 - clampf(k * 1.5f, 0, 1) * 20; P.srate = SR * powf(2.f, -clampf(k - .3f, 0, 1) * 4.5f);
    P.drop = clampf(k - .45f, 0, 1) * .6f; P.glitch = clampf(k - .6f, 0, 1) * 3.f; P.fold = clampf(k - .7f, 0, 1) * 1.2f;
    P.fbAmt = .25f + k * .55f; P.cut = 2200 - k * 1200; break; }
  case 5: P.fbMix = t > 8 ? .25f : .08f; break;
  case 6: P.fbColor = .4f * sinf(t * .35f); P.fbTime = .118f + .06f * sinf(t * .11f); P.fbAmt = .9f + .06f * clampf((t - 8) / 4, 0, 1) - .3f * clampf((t - 16) / 3, 0, 1); break;
  case 7: P.gFreeze = (t > 11.f && t < 17.f) ? 1 : 0; P.gPos = .5f + .3f * sinf(t * .21f); break;
  case 8: P.cut = 150.f + 1500.f * powf(.5f - .5f * cosf(t * TAU / 14.f), 1.5f); P.res = .82f + .08f * sinf(t * .9f); break;
  case 9: { int hb = (int)(t / (60.f / 92 * 2)); uint32_t h = hb * 2654435761u;
    static const float B[4] = { 24, 8, 5, 12 }, S[4] = { 48000, 8000, 4000, 16000 };
    P.bits = B[h % 4]; P.srate = S[(h >> 8) % 4]; break; }
  case 10: P.cut = t < 6 ? 400 + 2000 * t / 6 : t < 9.5f ? 900 : 400 + 2000 * clampf((t - 9.5f) / 4, 0, 1); break;
  case 12: P.cut = 500 + 2500 * (.5f - .5f * cosf(t * .7f)); P.fold = clampf(t / 7, 0, 1) * 1.2f * (t > 10 ? clampf((14 - t) / 4, .3f, 1) : 1);
    P.drop = (t > 6 && t < 9) ? .25f : .05f; break;
  }
}

/* ---------------- RENDER ------------------------------------------- */
static void wavWrite(const char *fn, float *buf, int n) {
  FILE *f = fopen(fn, "wb"); if (!f) { perror(fn); exit(1); }
  uint32_t data = n * 2 * 4, sr = 48000, br = sr * 8; uint16_t fmt = 3, ch = 2, ba = 8, bps = 32;
  fwrite("RIFF", 1, 4, f); uint32_t sz = 36 + data; fwrite(&sz, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
  uint32_t fl = 16; fwrite(&fl, 4, 1, f); fwrite(&fmt, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f);
  fwrite(&ba, 2, 1, f); fwrite(&bps, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f); fwrite(buf, 4, n * 2, f); fclose(f);
}
int main(int argc, char **argv) {
  if (argc < 3) { fprintf(stderr, "use: %s <preset 1-14> out.wav\n", argv[0]); return 1; }
  int id = atoi(argv[1]); if (id < 1 || id > 14) { fprintf(stderr, "preset 1-14\n"); return 1; } rs = 0x1234567u * id + 77; setup(id);
  int n = (int)(dur * SR) + (int)(SR * 1.5f); float *out = calloc(n * 2, sizeof(float));
  Dc dc[2] = { 0 }; const char *lastState = "";
  for (int i = 0; i < n; i++) {
    double t = i / SR;
    gWow = .8f * sinf((float)(TAU * .5 * t)) + .3f * sinf((float)(TAU * 5.7 * t));
    if ((i & 31) == 0) { automate((float)t); if (preset == 4 && strcmp(lastState, stateName)) { fprintf(stderr, "  %5.1fs  STATE → %s\n", t, stateName); lastState = stateName; } }
    while (ei < ne && E[ei].t <= t) { Ev *e = &E[ei++]; if (e->kind == 0) noteOn(e->a, e->b); else if (e->kind == 1) noteOff(e->a); else drumHit(e->a, e->b, e->c); }
    float l, r, gl = 0, gr = 0, dl, dr;
    voices(&l, &r);
    if (P.gMix > 0) { granular((l + r) * .5f, &gl, &gr); l = l * (1 - P.gMix) + gl * P.gMix * 1.6f; r = r * (1 - P.gMix) + gr * P.gMix * 1.6f; }
    drums(&dl, &dr);
    if (preset == 5 || preset == 6 || P.drumsFx) { l += dl; r += dr; dl = dr = 0; }   /* bubnjevi kroz FX */
    if (P.hiss > 0) { l += brand() * P.hiss; r += brand() * P.hiss; }
    if (P.cMix > 0) corrupt(&l, &r);
    feedback(&l, &r);
    l += dl; r += dr;
    reverb(&l, &r);
    l = dcb(&dc[0], l); r = dcb(&dc[1], r);
    float fade = t > dur ? clampf(1.f - (float)(t - dur) / 1.5f, 0, 1) : 1.f;
    out[2 * i] = l * P.gain * fade; out[2 * i + 1] = r * P.gain * fade;
  }
  /* master: RMS-normalizacija (≈ -15 dBFS RMS) + lookahead peak limiter, ceiling -1 dBFS */
  double ss = 0; for (int i = 0; i < n * 2; i++) ss += (double)out[i] * out[i];
  float rms = sqrtf((float)(ss / (n * 2))) + 1e-9f, g = powf(10.f, P.rmsDb / 20.f) / rms, pk = 0;
  for (int i = 0; i < n * 2; i++) out[i] *= g;
  const int LA = (int)(SR * .005f); const float ceil_ = .891f, rel = expf(-1.f / (SR * .12f)); float gr = 1.f;
  float *pkb = malloc(sizeof(float) * n);
  for (int i = 0; i < n; i++) { float a = fmaxf(fabsf(out[2 * i]), fabsf(out[2 * i + 1])); pkb[i] = a; if (a > pk) pk = a; }
  for (int i = n - 2; i >= 0; i--) pkb[i] = fmaxf(pkb[i], pkb[i + 1] * expf(-1.f / LA));   /* glatki lookahead */
  int lim = 0;
  for (int i = 0; i < n; i++) {
    float need = pkb[i] > ceil_ ? ceil_ / pkb[i] : 1.f;
    gr = need < gr ? need : need + (gr - need) * rel; if (gr < .999f) lim++;
    out[2 * i] = fmaxf(-ceil_, fminf(ceil_, out[2 * i] * gr)); out[2 * i + 1] = fmaxf(-ceil_, fminf(ceil_, out[2 * i + 1] * gr));
  }
  free(pkb);
  wavWrite(argv[2], out, n);
  fprintf(stderr, "%d  %-17s %.1fs  peak pre-lim %.1f dB, limiter aktivan %.0f%% vremena\n", id, NAMES[id], n / SR, 20 * log10f(pk), 100.f * lim / n);
  return 0;
}
