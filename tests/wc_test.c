/*
 * Why Cry? - LV2 test harness
 *
 * Loads the plugin with the raw LV2 C API and checks the measured
 * behaviour of the inductor-wah model and of the switchless MIDI engine:
 *   - the peak sweeps down from ~2 kHz (toe) to ~400 Hz (heel);
 *   - the six component sets put the peak in the expected ranges;
 *   - RANGE moves the sweep, Q changes the sharpness;
 *   - AUTO engages on a treadle CC and bypasses at the heel after RELEASE;
 *   - GATE/LATCH follow the switch CC; ALWAYS stays on;
 *   - lv2:enabled bypass is exact dry.
 *
 * MIDI is delivered through the LV2 atom sequence port (index 2) using
 * the host's urid:map, the same way mod-host does.
 *
 * Usage: ./wc_test /path/to/whycry.lv2/whycry_dsp.so
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <dlfcn.h>

#include "lv2host.h"

typedef struct _LV2_Descriptor LV2_Descriptor;
typedef void *LV2_Handle;

struct _LV2_Descriptor {
  const char *plugin_uri;
  LV2_Handle (*instantiate)(const LV2_Descriptor *, double, const char *,
                            const void *const *);
  void (*connect_port)(LV2_Handle, unsigned int, void *);
  void (*activate)(LV2_Handle);
  void (*run)(LV2_Handle, unsigned int);
  void (*deactivate)(LV2_Handle);
  void (*cleanup)(LV2_Handle);
  void *reserved;
};

/* DPF LV2 port layout (see bin/whycry.lv2/whycry_dsp.ttl):
   0 in, 1 out, 2 events_in, 3 WAH .. 13 HEEL, 14 lv2:enabled */
enum { WAH, MODEL, Q, RANGE, LEVEL, MIX, MIDI_CC, MIDI_SW, MIDI_MODE,
       RELEASE, HEEL, NCTRL };
#define P_IN       0
#define P_OUT      1
#define P_EVENTS   2
#define P_CTRL0    3
#define P_ENABLED  14

#define BLOCK 1024
#define SEQ_CAP 4096

/* minimal atom layout (matches lv2/atom/atom.h) */
typedef struct { uint32_t size, type; } Atom;
typedef struct { int64_t frames; Atom body; } AtomEvent;
typedef struct { Atom atom; uint32_t unit, pad; } AtomSequence;

static int failures = 0;
static const LV2_Descriptor *desc;
static float ctrl[NCTRL];
static float enabled = 1.0f;
static float in[BLOCK], out[BLOCK];
static uint8_t seq_buf[SEQ_CAP] __attribute__((aligned(8)));
static LV2_URID urid_seq, urid_midi;

static void
check(int ok, const char *msg)
{
  printf("%s: %s\n", ok ? "PASS" : "FAIL", msg);
  if (!ok)
    ++failures;
}

static void
defaults(void)
{
  ctrl[WAH] = 5.0f; ctrl[MODEL] = 0.0f; ctrl[Q] = 10.0f; ctrl[RANGE] = 2.0f;
  ctrl[LEVEL] = 5.0f; ctrl[MIX] = 10.0f;
  ctrl[MIDI_CC] = 11.0f; ctrl[MIDI_SW] = 64.0f; ctrl[MIDI_MODE] = 0.0f;
  ctrl[RELEASE] = 400.0f; ctrl[HEEL] = 0.5f;
}

static void
seq_reset(void)
{
  AtomSequence *s = (AtomSequence *)seq_buf;
  s->atom.size = 8;                 /* body: unit + pad */
  s->atom.type = urid_seq;
  s->unit = 0;
  s->pad = 0;
}

static void
seq_cc(int frame, int cc, int val)
{
  AtomSequence *s = (AtomSequence *)seq_buf;
  uint8_t *p = seq_buf + 8 + s->atom.size;
  AtomEvent *e = (AtomEvent *)p;
  e->frames = frame;
  e->body.size = 3;
  e->body.type = urid_midi;
  p[16] = 0xB0;
  p[17] = (uint8_t)cc;
  p[18] = (uint8_t)val;
  memset(p + 19, 0, 5);
  s->atom.size += 24;
}

static LV2_Handle
open_plugin(double sr)
{
  LV2_Handle h = desc->instantiate(desc, sr, NULL,
                                   (const void *const *)host_get_features(BLOCK));
  if (!h)
    return NULL;
  for (int i = 0; i < NCTRL; ++i)
    desc->connect_port(h, P_CTRL0 + i, &ctrl[i]);
  enabled = 1.0f;
  desc->connect_port(h, P_ENABLED, &enabled);
  desc->connect_port(h, P_EVENTS, seq_buf);
  desc->connect_port(h, P_OUT, out);
  desc->connect_port(h, P_IN, in);
  seq_reset();
  desc->activate(h);
  return h;
}

static void
close_plugin(LV2_Handle h)
{
  desc->deactivate(h);
  desc->cleanup(h);
}

/* Render `total` samples of `sig` through `h` in fixed BLOCK chunks
   (pat == NULL) or in the repeating block-size pattern `pat`. A host may
   run in freewheeling/offline mode and pick any block size, so the output
   must not depend on the chunking. */
static void
render_blockpattern(LV2_Handle h, const float *sig, float *dst, int total,
                    const int *pat, int npat)
{
  int pos = 0, k = 0;
  while (pos < total) {
    int n = pat ? pat[k++ % npat] : BLOCK;
    if (n > total - pos)
      n = total - pos;
    memcpy(in, sig + pos, (size_t)n * sizeof(float));
    desc->run(h, (uint32_t)n);
    memcpy(dst + pos, out, (size_t)n * sizeof(float));
    seq_reset();
    pos += n;
  }
}

static double
db(double x)
{
  return 20.0 * log10(x + 1e-30);
}

/* run one block of the current `in` buffer */
static void
run_block(LV2_Handle h)
{
  desc->run(h, BLOCK);
  seq_reset();
}

/* continuous-phase sine for `secs`; returns the rms over the last block */
static double
sine_rms(LV2_Handle h, double sr, double freq, double amp, double secs, int *finite)
{
  static double phase = 0;
  int nblocks = (int)(secs * sr / BLOCK) + 1;
  double acc = 0;
  *finite = 1;
  for (int b = 0; b < nblocks; ++b) {
    for (int i = 0; i < BLOCK; ++i)
      in[i] = (float)(amp * sin(2.0 * M_PI * freq * phase++ / sr));
    run_block(h);
    if (b == nblocks - 1) {
      for (int i = 0; i < BLOCK; ++i) {
        if (!isfinite(out[i]))
          *finite = 0;
        acc += (double)out[i] * out[i];
      }
    }
  }
  return sqrt(acc / BLOCK);
}

static void
advance(LV2_Handle h, long samples)
{
  while (samples > 0) {
    int n = samples > BLOCK ? BLOCK : (int)samples;
    memset(in, 0, sizeof(float) * n);
    seq_reset();
    desc->run(h, n);
    samples -= n;
  }
}

/* run a sine, sending `cc`/`val` on the first block */
static double
sine_with_cc(LV2_Handle h, double sr, double freq, double amp, double secs,
             int cc, int val, int *finite)
{
  static double phase = 0;
  int nblocks = (int)(secs * sr / BLOCK) + 1;
  double acc = 0;
  *finite = 1;
  for (int b = 0; b < nblocks; ++b) {
    if (b == 0)
      seq_cc(0, cc, val);
    for (int i = 0; i < BLOCK; ++i)
      in[i] = (float)(amp * sin(2.0 * M_PI * freq * phase++ / sr));
    run_block(h);
    if (b == nblocks - 1) {
      for (int i = 0; i < BLOCK; ++i) {
        if (!isfinite(out[i]))
          *finite = 0;
        acc += (double)out[i] * out[i];
      }
    }
  }
  return sqrt(acc / BLOCK);
}

static double
peak_freq(LV2_Handle h, double sr, double lo, double hi)
{
  double bestf = lo, best = -1;
  int fin;
  const int steps = 36;
  for (int i = 0; i < steps; ++i) {
    const double f = lo * pow(hi / lo, i / (double)(steps - 1));
    const double r = sine_rms(h, sr, f, 0.2, 0.30, &fin);
    if (r > best) { best = r; bestf = f; }
  }
  return bestf;
}

int
main(int argc, char **argv)
{
  if (argc < 2) {
    fprintf(stderr, "usage: %s plugin.so\n", argv[0]);
    return 1;
  }
  void *lib = dlopen(argv[1], RTLD_NOW);
  if (!lib) {
    fprintf(stderr, "cannot dlopen %s: %s\n", argv[1], dlerror());
    return 1;
  }
  const LV2_Descriptor *(*desc_fn)(unsigned int) =
    (const LV2_Descriptor * (*)(unsigned int)) dlsym(lib, "lv2_descriptor");
  desc = desc_fn ? desc_fn(0) : NULL;
  check(desc != NULL && desc->plugin_uri != NULL, "lv2_descriptor(0)");
  if (!desc)
    return 1;

  urid_seq = host_map(NULL, "http://lv2plug.in/ns/ext/atom#Sequence");
  urid_midi = host_map(NULL, "http://lv2plug.in/ns/ext/midi#MidiEvent");

  const double SR = 48000;
  int fin;
  double r, r1, r2;
  char msg[240];

  defaults();
  LV2_Handle h = open_plugin(SR);
  check(h != NULL, "instantiate @48k");
  if (!h)
    return 1;

  /* --- AUTO starts bypassed until the treadle sends a CC ----------- */
  {
    ctrl[MIDI_MODE] = 0.0f;
    advance(h, (long)(0.2 * SR));
    r = sine_rms(h, SR, 1000, 0.5, 0.3, &fin);
    double dry = 0.5 / sqrt(2.0);
    snprintf(msg, sizeof msg, "AUTO idle: bypassed (rms %.3f, dry %.3f)", r, dry);
    check(fin && fabs(r - dry) < 0.02, msg);

    ctrl[WAH] = 5.0f;
    r = sine_with_cc(h, SR, 1000, 0.5, 0.4, 11, 80, &fin);
    snprintf(msg, sizeof msg, "AUTO: CC 11 engages (rms %.3f, wet)", r);
    check(fin && r > 0.02, msg);
  }

  /* --- AUTO: a host/UI parameter change counts as activity --------- */
  {
    defaults();
    ctrl[MIDI_MODE] = 0.0f; ctrl[RELEASE] = 300.0f; ctrl[WAH] = 0.0f;
    advance(h, (long)(0.6 * SR));
    r = sine_rms(h, SR, 800, 0.3, 0.2, &fin);
    check(fin && fabs(r - 0.3 / sqrt(2.0)) < 0.02, "AUTO: heel before host move = dry");
    ctrl[WAH] = 8.0f;
    r = sine_rms(h, SR, 800, 0.3, 0.4, &fin);
    check(fin && r > 0.001, "AUTO: host WAH change engages");
    ctrl[WAH] = 0.0f;
    advance(h, (long)(0.5 * SR));
    r = sine_rms(h, SR, 800, 0.3, 0.2, &fin);
    check(fin && fabs(r - 0.3 / sqrt(2.0)) < 0.02, "AUTO: host WAH at heel releases");
  }

  /* --- exact dry through lv2:enabled ------------------------------- */
  enabled = 0.0f;
  advance(h, (long)(0.05 * SR));
  for (int i = 0; i < BLOCK; ++i)
    in[i] = (float)(0.5 * sin(2.0 * M_PI * 1000.0 * i / SR));
  run_block(h);
  double maxdiff = 0;
  for (int i = 0; i < BLOCK; ++i)
    maxdiff = fmax(maxdiff, fabs((double)out[i] - in[i]));
  check(maxdiff < 1e-6, "lv2:enabled off: output == input (exact dry)");
  enabled = 1.0f;

  /* --- sweep: heel low, toe high ---------------------------------- */
  ctrl[MIDI_MODE] = 3.0f;            /* ALWAYS for the static tests */
  advance(h, (long)(0.1 * SR));
  for (int m = 0; m < 6; ++m) {
    ctrl[MODEL] = (float)m;
    ctrl[WAH] = 0.0f;
    ctrl[RANGE] = 2.0f;
    ctrl[Q] = 10.0f;
    advance(h, (long)(0.2 * SR));
    double fheel = peak_freq(h, SR, 110, 4000);
    ctrl[WAH] = 10.0f;
    advance(h, (long)(0.2 * SR));
    double ftoe = peak_freq(h, SR, 110, 4000);
    const char *names[6] = { "Classic", "Original", "Buffered", "Brit", "Modern", "Bass" };
    snprintf(msg, sizeof msg, "MODEL %-8s: peak %.0f Hz heel -> %.0f Hz toe (%.1fx)",
             names[m], fheel, ftoe, ftoe / fheel);
    check(fin && ftoe > fheel * 1.8 && fheel > 90 && ftoe < 4000, msg);
  }

  /* --- model differences at a fixed treadle ------------------------ */
  {
    ctrl[WAH] = 3.0f;
    ctrl[MODEL] = 0.0f; ctrl[RANGE] = 2.0f; ctrl[Q] = 10.0f;
    advance(h, (long)(0.2 * SR));
    double f0 = peak_freq(h, SR, 150, 3000);
    ctrl[MODEL] = 1.0f;               /* Original: 660 mH, lower */
    advance(h, (long)(0.2 * SR));
    double f1 = peak_freq(h, SR, 150, 3000);
    ctrl[MODEL] = 3.0f;               /* Brit: lower still */
    advance(h, (long)(0.2 * SR));
    double f3 = peak_freq(h, SR, 150, 3000);
    ctrl[MODEL] = 5.0f;               /* Bass: much lower */
    advance(h, (long)(0.2 * SR));
    double f5 = peak_freq(h, SR, 80, 3000);
    snprintf(msg, sizeof msg, "model voicing: Classic %.0f, Original %.0f, Brit %.0f, Bass %.0f Hz",
             f0, f1, f3, f5);
    check(f1 < f0 * 0.98 && f3 < f0 * 0.85 && f5 < f0 * 0.6, msg);
  }

  /* --- RANGE: position 1 is brighter than position 6 -------------- */
  {
    ctrl[MODEL] = 0.0f; ctrl[WAH] = 8.0f; ctrl[Q] = 10.0f;
    ctrl[RANGE] = 0.0f;
    advance(h, (long)(0.2 * SR));
    double a500 = sine_rms(h, SR, 500, 0.2, 0.30, &fin);
    double a2000 = sine_rms(h, SR, 2000, 0.2, 0.30, &fin);
    ctrl[RANGE] = 5.0f;
    advance(h, (long)(0.2 * SR));
    double b500 = sine_rms(h, SR, 500, 0.2, 0.30, &fin);
    double b2000 = sine_rms(h, SR, 2000, 0.2, 0.30, &fin);
    const double ratio1 = a2000 / (a500 + 1e-30);
    const double ratio6 = b2000 / (b500 + 1e-30);
    snprintf(msg, sizeof msg,
             "RANGE: 2 kHz/500 Hz ratio %.2f at position 1, %.2f at position 6",
             ratio1, ratio6);
    check(fin && ratio1 > ratio6 * 1.5, msg);
    ctrl[RANGE] = 2.0f;
  }

  /* --- Q: lower Q broadens the peak (less level at resonance) ------ */
  {
    ctrl[MODEL] = 0.0f; ctrl[WAH] = 2.0f; ctrl[RANGE] = 2.0f;
    ctrl[Q] = 10.0f;
    advance(h, (long)(0.2 * SR));
    double f = peak_freq(h, SR, 200, 3000);
    double rq10 = sine_rms(h, SR, f, 0.2, 0.3, &fin);
    ctrl[Q] = 0.0f;
    advance(h, (long)(0.2 * SR));
    double rq0 = sine_rms(h, SR, f, 0.2, 0.3, &fin);
    snprintf(msg, sizeof msg, "Q: at %.0f Hz, Q10 %.1f dB vs Q0 %.1f dB",
             f, db(rq10 / 0.1414), db(rq0 / 0.1414));
    check(fin && rq10 > rq0 * 1.1, msg);
    ctrl[Q] = 10.0f;
  }

  /* --- AUTO release at the heel ----------------------------------- */
  {
    defaults();
    ctrl[MIDI_MODE] = 0.0f; ctrl[RELEASE] = 300.0f; ctrl[HEEL] = 0.5f;
    advance(h, (long)(0.1 * SR));
    /* engage and move to mid */
    r = sine_with_cc(h, SR, 800, 0.3, 0.25, 11, 90, &fin);
    check(fin && r > 0.001, "AUTO: engaged at CC 90");
    /* heel: still wet for 300 ms, then dry */
    seq_cc(0, 11, 0);
    memset(in, 0, sizeof in);
    desc->run(h, BLOCK);
    seq_reset();
    double wet_after_100 = sine_rms(h, SR, 800, 0.3, 0.10, &fin);
    check(fin && wet_after_100 > 0.001, "AUTO: still wet 100 ms after heel");
    double dry_after_600 = sine_rms(h, SR, 800, 0.3, 0.60, &fin);
    snprintf(msg, sizeof msg, "AUTO: dry 600 ms after heel (rms %.3f)", dry_after_600);
    check(fin && fabs(dry_after_600 - 0.3 / sqrt(2.0)) < 0.02, msg);
    /* moving again re-engages */
    r = sine_with_cc(h, SR, 800, 0.3, 0.25, 11, 60, &fin);
    check(fin && r > 0.001, "AUTO: re-engages on the next treadle CC");
  }

  /* --- GATE and LATCH --------------------------------------------- */
  {
    defaults();
    ctrl[MIDI_MODE] = 1.0f;          /* GATE */
    advance(h, (long)(0.1 * SR));
    r = sine_with_cc(h, SR, 800, 0.3, 0.20, 64, 0, &fin);
    check(fin && fabs(r - 0.3 / sqrt(2.0)) < 0.02, "GATE: switch off = dry");
    r = sine_with_cc(h, SR, 800, 0.3, 0.20, 64, 127, &fin);
    check(fin && r > 0.001, "GATE: switch on = wet");

    defaults();
    ctrl[MIDI_MODE] = 2.0f;          /* LATCH */
    advance(h, (long)(0.1 * SR));
    r = sine_with_cc(h, SR, 800, 0.3, 0.20, 64, 127, &fin);
    double latch_on = r;
    r = sine_with_cc(h, SR, 800, 0.3, 0.20, 64, 0, &fin);
    double latch_hold = r;
    snprintf(msg, sizeof msg, "LATCH: first press %.3f, release %.3f (holds on)",
             latch_on, latch_hold);
    check(fin && latch_on > 0.001 && latch_hold > 0.001, msg);
    r = sine_with_cc(h, SR, 800, 0.3, 0.20, 64, 127, &fin);
    double latch_off = r;
    snprintf(msg, sizeof msg, "LATCH: second press = dry (%.3f)", latch_off);
    check(fin && fabs(latch_off - 0.3 / sqrt(2.0)) < 0.02, msg);
  }

  /* --- ALWAYS stays on, independent of the switch ------------------ */
  {
    defaults();
    ctrl[MIDI_MODE] = 3.0f;
    advance(h, (long)(0.2 * SR));
    r = sine_rms(h, SR, 800, 0.3, 0.3, &fin);
    check(fin && r > 0.001, "ALWAYS: wet without any MIDI");
  }

  /* --- silence ---------------------------------------------------- */
  {
    defaults();
    ctrl[MIDI_MODE] = 3.0f;
    advance(h, (long)(1.0 * SR));
    double m = 0;
    for (int i = 0; i < BLOCK; ++i)
      m = fmax(m, fabs(out[i]));
    check(m < 1e-5, "silence in: silence out");
  }

  /* --- stress: every model, range and Q --------------------------- */
  {
    int stable = 1;
    srand(7);
    ctrl[MIDI_MODE] = 3.0f;
    for (int b = 0; b < 2048 && stable; ++b) {
      if (b % 8 == 0) {
        ctrl[MODEL] = (float)(rand() % 6);
        ctrl[WAH] = (rand() % 101) / 10.0f;
        ctrl[Q] = (rand() % 101) / 10.0f;
        ctrl[RANGE] = (float)(rand() % 6);
      }
      for (int i = 0; i < BLOCK; ++i)
        in[i] = (rand() % 2001 / 1000.0f - 1.0f) * 0.7f;
      run_block(h);
      for (int i = 0; i < BLOCK; ++i)
        if (!isfinite(out[i]) || fabsf(out[i]) > 2.5f)
          stable = 0;
    }
    check(stable, "2048 blocks noise + random model/wah/Q/range: finite, bounded");
  }

  close_plugin(h);

  /* --- sample rates ------------------------------------------------ */
  {
    const double rates[] = { 44100, 88200, 96000, 192000 };
    for (int i = 0; i < 4; ++i) {
      defaults();
      ctrl[MIDI_MODE] = 3.0f;
      LV2_Handle h2 = open_plugin(rates[i]);
      r = h2 ? sine_rms(h2, rates[i], 1000, 0.5, 0.5, &fin) : -1;
      snprintf(msg, sizeof msg, "@%.0f Hz: finite, sensible level (rms %.3f)",
               rates[i], r);
      check(h2 && fin && r > 0.005 && r < 2.0, msg);
      if (h2)
        close_plugin(h2);
    }
  }

  /* ---- freewheeling: block size must not change the output ----------- */
  {
    static float sig[4096], fixed[4096], patched[4096];
    const int pat[] = { 1, 3, 7, 33, 2, BLOCK - 1, 5, BLOCK / 2 };
    char msg[160];
    for (int i = 0; i < 4096; ++i)
      sig[i] = (i == 0) ? 0.5f : (i == 700) ? -0.25f : 0.0f;
    defaults();
    LV2_Handle ha = open_plugin(48000.0);
    render_blockpattern(ha, sig, fixed, 4096, NULL, 0);
    close_plugin(ha);
    defaults();
    LV2_Handle hb = open_plugin(48000.0);
    render_blockpattern(hb, sig, patched, 4096, pat,
                        (int)(sizeof pat / sizeof pat[0]));
    close_plugin(hb);
    double maxdiff = 0.0;
    for (int i = 0; i < 4096; ++i) {
      double d = fabs(fixed[i] - patched[i]);
      if (d > maxdiff)
        maxdiff = d;
    }
    snprintf(msg, sizeof msg,
             "block size 1..%d does not change the output (maxdiff %.1e)",
             BLOCK, maxdiff);
    check(ha && hb && maxdiff < 1e-6, msg);
  }

  dlclose(lib);
  printf("\n%s (%d failure%s)\n", failures ? "TESTS FAILED" : "ALL TESTS PASSED",
         failures, failures == 1 ? "" : "s");
  return failures ? 1 : 0;
}
