/*
 * Why Cry? - CPU measurement.
 *
 * Loads the LV2 DSP, runs 60 s of audio in 256-sample blocks and reports
 * the percentage of one x86-64 core.  Two cases: a static treadle (the
 * coefficient solve is skipped) and a treadle moving every block (the
 * circuit solve, root factoring and section update run every block).
 *
 * Usage: ./wc_cpu /path/to/whycry_dsp.so
 *
 * Copyright (C) 2026 Dataforte
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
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

enum { WAH, MODEL, Q, RANGE, LEVEL, MIX, MIDI_CC, MIDI_SW, MIDI_MODE,
       RELEASE, HEEL, NCTRL };
#define P_IN 0
#define P_OUT 1
#define P_EVENTS 2
#define P_CTRL0 3
#define P_ENABLED 14
#define BLOCK 256

static double now(void)
{
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec + ts.tv_nsec * 1e-9;
}

int main(int argc, char **argv)
{
  if (argc < 2) {
    fprintf(stderr, "usage: %s plugin.so\n", argv[0]);
    return 1;
  }
  void *lib = dlopen(argv[1], RTLD_NOW);
  if (!lib) { fprintf(stderr, "%s\n", dlerror()); return 1; }
  const LV2_Descriptor *(*fn)(unsigned) =
    (const LV2_Descriptor * (*)(unsigned)) dlsym(lib, "lv2_descriptor");
  const LV2_Descriptor *desc = fn(0);

  static float ctrl[NCTRL];
  static float in[BLOCK], out[BLOCK];
  static uint8_t events[256] __attribute__((aligned(8)));
  ctrl[WAH] = 5; ctrl[MODEL] = 0; ctrl[Q] = 10; ctrl[RANGE] = 2;
  ctrl[LEVEL] = 5; ctrl[MIX] = 10; ctrl[MIDI_CC] = 11; ctrl[MIDI_SW] = 64;
  ctrl[MIDI_MODE] = 3; ctrl[RELEASE] = 400; ctrl[HEEL] = 0.5f;
  float enabled = 1.0f;

  const double SR = 48000.0;
  const int blocks = (int)(60.0 * SR / BLOCK);
  for (int mode = 0; mode < 2; ++mode) {
    LV2_Handle h = desc->instantiate(desc, SR, NULL,
                                     (const void *const *)host_get_features(BLOCK));
    memset(events, 0, sizeof events);
    {
      const LV2_URID seq = host_map(NULL, "http://lv2plug.in/ns/ext/atom#Sequence");
      uint32_t *p32 = (uint32_t *)events;
      p32[0] = 8;      /* atom.size: sequence body (unit + pad) */
      p32[1] = seq;
      p32[2] = 0;
      p32[3] = 0;
    }
    for (int i = 0; i < NCTRL; ++i)
      desc->connect_port(h, P_CTRL0 + i, &ctrl[i]);
    desc->connect_port(h, P_ENABLED, &enabled);
    desc->connect_port(h, P_EVENTS, events);
    desc->connect_port(h, P_OUT, out);
    desc->connect_port(h, P_IN, in);
    desc->activate(h);

    double t0 = now();
    for (int b = 0; b < blocks; ++b) {
      for (int i = 0; i < BLOCK; ++i)
        in[i] = 0.2f * sinf(2.0f * (float)M_PI * 220.0f * (b * BLOCK + i) / (float)SR);
      if (mode == 1)
        ctrl[WAH] = 5.0f + 4.0f * sinf(2.0f * (float)M_PI * b / 200.0f);
      desc->run(h, BLOCK);
    }
    double dt = now() - t0;
    printf("%s: %.2f s for 60 s audio = %.3f %% of one core (%.0fx realtime)\n",
           mode ? "sweeping treadle" : "static treadle", dt, 100.0 * dt / 60.0,
           60.0 / dt);
    desc->deactivate(h);
    desc->cleanup(h);
  }
  dlclose(lib);
  return 0;
}
