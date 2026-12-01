/*
 * Why Cry? - switchless inductor wah
 * Copyright (C) 2026 Dataforte
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef DISTRHO_PLUGIN_INFO_H_INCLUDED
#define DISTRHO_PLUGIN_INFO_H_INCLUDED

#define DISTRHO_PLUGIN_BRAND   "Dataforte"
#define DISTRHO_PLUGIN_NAME    "Why Cry?"
#define DISTRHO_PLUGIN_URI     "http://dataforte.net/plugins/whycry"
#define DISTRHO_PLUGIN_CLAP_ID "net.dataforte.whycry"

#define DISTRHO_PLUGIN_BRAND_ID  Dfte
#define DISTRHO_PLUGIN_UNIQUE_ID WyCr

#define DISTRHO_PLUGIN_HAS_UI          1
#define DISTRHO_PLUGIN_IS_RT_SAFE      1
#define DISTRHO_PLUGIN_NUM_INPUTS      1
#define DISTRHO_PLUGIN_NUM_OUTPUTS     1
#define DISTRHO_PLUGIN_WANT_MIDI_INPUT 1
#define DISTRHO_PLUGIN_WANT_PROGRAMS   1
// static modgui shipped in modgui/ (rendered from Artwork.hpp), not DPF's
// generated one; this only adds the manifest reference to modgui.ttl
#define DISTRHO_PLUGIN_USES_MODGUI        1
#define DISTRHO_PLUGIN_USES_CUSTOM_MODGUI 1

#define DISTRHO_PLUGIN_LV2_CATEGORY    "lv2:FilterPlugin"
#define DISTRHO_PLUGIN_VST3_CATEGORIES "Fx|Filter|Mono"
#define DISTRHO_PLUGIN_CLAP_FEATURES   "audio-effect", "filter", "mono"

#define DISTRHO_UI_USE_CAIRO       1
#define DISTRHO_UI_USER_RESIZABLE  1
#define DISTRHO_UI_DEFAULT_WIDTH   320
#define DISTRHO_UI_DEFAULT_HEIGHT  640

// Parameter order matches presets/whycry.json.  WAH/MODEL/Q/RANGE are
// wrapper-side (they select/evaluate the circuit model); LEVEL and MIX are
// the only parameters the Faust DSP sees, plus the coefficient ports the
// wrapper writes.  Bypass is ours.
enum Parameters {
    kParamWah,        // treadle, 0 heel .. 10 toe
    kParamModel,      // circuit: Classic, Original, Buffered, Brit, Modern, Bass
    kParamQ,          // Q pot (series R in the inductor branch), 0..10
    kParamRange,      // six-position sweep-cap switch, 0..5
    kParamLevel,      // output trim, 5 = 0 dB
    kParamMix,        // dry/wet, 10 = stock pedal
    kParamMidiCc,     // CC number for the treadle
    kParamMidiSw,     // CC number for the engage switch
    kParamMidiMode,   // 0 Auto, 1 Gate, 2 Latch, 3 Always
    kParamRelease,    // auto-bypass time at heel, ms
    kParamHeel,       // heel threshold, 0..10
    kParamBypass,
    kParamCount
};

#endif // DISTRHO_PLUGIN_INFO_H_INCLUDED
