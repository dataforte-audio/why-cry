#pragma once

#ifndef WC_WHYCRY_H
#define WC_WHYCRY_H

#define WCPLUGIN_URI "http://dataforte.net/plugins/whycry"

// Control ports in the order of the faust sliders in
// src/whycry.dsp (dsp2cc binds them by this enum).  c0..c13 are the
// section coefficients, written by the wrapper each block; level and mix
// are the only DSP controls the host sees.  The wrapper-side
// WAH/MODEL/Q/RANGE parameters are not connected to the DSP.
typedef enum
{
  C0,
  C1,
  C2,
  C3,
  C4,
  C5,
  C6,
  C7,
  C8,
  C9,
  C10,
  C11,
  C12,
  C13,
  LEVEL,
  MIX,
  EFFECTS_OUTPUT,
  EFFECTS_INPUT,
} PortIndex;

#endif // WC_WHYCRY_H
