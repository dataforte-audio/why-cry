# Why Cry?

<p align="center">
  <img src="screenshot.png" alt="Why Cry? GUI" width="320">
</p>

A **switchless inductor wah** as an LV2 (with a modgui), VST3 and CLAP
plugin and a standalone JACK app. It models the classic two-transistor
inductor wah circuit with symbolic nodal analysis, carries six traced
component sets, and is played from a MIDI expression pedal: the treadle is
a CC, the effect engages when you move the pedal and drops back to true
bypass when you park it at the heel.

The name is a question because a wah is the guitarist's "why cry?" — the
vocal *waaah* of a trumpet mute. The original circuits are named only in
this document; the plugin, its presets and its GUI use our own descriptive
labels.

## The circuit and the six models

A classic inductor wah is a common-emitter gain stage wrapped around an
inductor, a fixed capacitor and a treadle pot. The pot does not tune an LC
filter directly: its wiper drives an emitter follower whose output is fed
back through the fixed capacitor to the bottom of the inductor, so the
capacitor looks *bigger* as the feedback rises. That "variable capacitor"
moves the resonant peak — the explanation is R.G. Keen's
[The Technology of Wah Pedals](http://www.geofex.com/article_folders/wahpedl/wahped.htm)
(1999), and it is what the model solves.

`tools/gen_tf.py` builds each circuit as a linear network at the Q1 DC
operating point (hybrid-pi, β = 800, Vbe = 0.65 V, 9 V supply): the input
R/C, rπ and gm, the collector/emitter loads, the bias network (AC-grounded
by the 4.7–10 µF cap), the inductor with its winding resistance, the
damping resistor, the 1.5 kΩ base resistor, the feedback capacitor, the
emitter follower (ideal unity buffer), the 100 kΩ treadle pot, the
coupling capacitors and the output load. The result is a 5th-order H(s)
whose coefficients are polynomials in the treadle fraction and linear in
the Q pot's series resistance. The wrapper evaluates it once per block,
factors it into one biquad and three first-order sections, and hands the
section coefficients to the Faust DSP.

| MODEL | Traced circuit (documentation only) | Key values | Peak sweep, heel → toe |
|---|---|---|---|
| **Classic** | Vox V847 / Thomas Organ Cry Baby | 68 k input, 510 Ω emitter, 100 k bias, 500 mH, 33 k damping | ≈420 Hz → 2.2 kHz |
| **Original** | Vox Clyde McCoy, 1967 | 660 mH, 100 k damping (the sharper "vintage" peak) | ≈380 Hz → 2.0 kHz |
| **Buffered** | Dunlop GCB-95 | input buffer, 390 Ω emitter, 82 k bias, 500 mH, 33 k damping | ≈390 Hz → 2.2 kHz |
| **Brit** | Colorsound inductor wah | 100 k input, 100 Ω emitter, no damping resistor, 10 µF, 100 k/100 k output divider | ≈270 Hz → 2.2 kHz |
| **Modern** | 535Q-style hot-rod | buffered GCB-95, 100 k damping, variable Q, six-position range switch | ≈390 Hz → 2.2 kHz at stock Q |
| **Bass** | bass-tuned GCB-95 | 0.1 µF input, 47 nF sweep cap, 47 k damping | ≈150 Hz → 1.1 kHz |

Sources: ElectroSmash's
[GCB-95](https://electrosmash.com/crybaby-gcb-95) and
[V847](https://electrosmash.com/vox-v847-analysis) analyses (parts lists and
the 750 Hz mid / 450 Hz–1.6 kHz sweep); the Circuit Bench models of the
[Vox Clyde McCoy/Cry Baby](https://bench.swellamps.com/wah-inductor-1967/)
(660 mH, 100 k damping, 400 Hz–2 kHz) and the
[Colorsound Wah-Swell](https://bench.swellamps.com/wah-swell-1970/)
(grounded emitter, no damping); Phillip Bryant's fuzzcentral Colorsound
schematic (2003); and the freestompboxes/pedalpcb measurements of Colorsound
inductors (482–520 mH, 27–28 Ω). The 535Q's six-position switch is
documented as 3.9 nF–47 nF around the stock 10 nF and its Q as a small
series resistance in the inductor branch; we use a wider 0–4.7 kΩ range so
the Q knob is useful on every model.

The **Q** knob is that series resistance (10 = 0 Ω, sharpest; 0 = 4.7 kΩ,
broadest). **RANGE** scales the model's sweep capacitor by
0.39 / 0.68 / 1 / 1.5 / 2.7 / 4.7×, so position 3 is the stock pedal and
position 1 is the brightest. **LEVEL** is a ±18 dB output trim (5 = unity)
and **MIX** blends the clean signal (10 = the stock, fully wet pedal). The
six models are level-matched at mid-treadle.

## MIDI and the switchless engine

The treadle is a MIDI CC, default **CC 11** (expression). The same CC
engages the effect; a second CC, default **CC 64**, is the switch for the
non-auto modes.

| MODE | Behaviour |
|---|---|
| **Auto** | Any treadle CC engages. When the treadle is at or below HEEL and stays there for RELEASE ms, the plugin crossfades to true bypass. Moving the pedal up again re-engages, and a parked toe stays on (cocked wah). |
| **Gate** | On while the switch CC is ≥ 64, off below it. |
| **Latch** | Each switch-CC press (rising through 64) toggles on/off. |
| **Always** | Always on; the treadle only sets the position. |

`RELEASE` is 0–2000 ms (default 400) and `HEEL` is the treadle value
counted as heel-down (default 0.5). The plugin listens on all MIDI
channels. The host's own bypass (`lv2_enabled` / the DPF bypass) is
independent of the auto engine: it is a hard mute-to-dry that the host can
automate.

The audio path crossfades over 10 ms, and the DSP keeps running while
bypassed so re-engaging is seamless. The dry path is bit-exact when
bypassed.

> **UI note:** the plugin's MIDI CC updates the audio and its internal
> WAH value, but a host does not necessarily echo a plugin-side value back
> to the GUI. For the on-screen treadle (desktop or modgui) to follow the
> pedal, map the same CC to the WAH parameter in mod-ui's MIDI learn; the
> modgui JS then receives the host `change` and animates the SVG. The
> auto-engage works without that mapping. A host/UI WAH change after
> activation also counts as activity in AUTO (but loading a preset does
> not), so dragging the on-screen treadle plays the effect. The ACTIVE
> lamp follows the host bypass. The WAH parameter can also be automated
> normally.

## Controls

| Control | Range | Default | Meaning |
|---|---|---|---|
| WAH | 0–10 | 5 | Treadle: heel (low peak) to toe (high peak) |
| MODEL | 6 positions | Classic | Circuit component set |
| Q | 0–10 | 10 | Series resistance in the inductor branch: 10 sharp, 0 broad |
| RANGE | 6 positions | 3 (1×) | Sweep-cap multiplier: 1 brightest, 6 deepest |
| LEVEL | 0–10 | 5 | Output trim, 5 = 0 dB, 0/10 = −18/+18 dB |
| MIX | 0–10 | 10 | Dry/wet; 10 = the stock pedal |
| CC | 0–127 | 11 | MIDI CC for the treadle (setup: host/settings) |
| SW CC | 0–127 | 64 | MIDI CC for the GATE/LATCH switch (setup) |
| MODE | Auto/Gate/Latch/Always | Auto | Engage logic (setup) |
| RELEASE | 0–2000 ms | 400 | Auto mode: heel time before bypass (setup) |
| HEEL | 0–10 | 0.5 | Auto mode: treadle value counted as heel (setup) |

## Presets

`presets/whycry.json` is the source of truth; `make presets` regenerates
`plugins/WhyCry/Presets.hpp`. Program 0 is the default. The presets are
house settings — a treadle position is a performance gesture, and none of
the pedals has published artist settings, so no artist values are invented.

| Preset | Model | WAH | Q | RANGE | Notes |
|---|---|---|---|---|---|
| Classic sweep | Classic | 5 | 10 | 3 | plugin default, auto-engage on CC 11 |
| 1967 original | Original | 5 | 10 | 3 | 660 mH, sharper peak |
| Buffered funk | Buffered | 4.5 | 10 | 3 | buffered 1980s circuit |
| Brit vowel | Brit | 5 | 10 | 3 | lower, throatier Colorsound sweep |
| Modern bright | Modern | 5 | 7 | 2 | Q backed off, bright range |
| Bass blend | Bass | 4 | 8 | 3 | low sweep with a clean blend |
| Cocked wah | Classic | 8.5 | 10 | 3 | ALWAYS mode, parked toe |
| Bright range | Classic | 5 | 10 | 1 | range switch at its highest |
| Deep range | Original | 5 | 10 | 6 | range switch at its lowest |

## GUI

The UI is drawn with cairo in a 320×825 design space and is resizable
(aspect kept, from 0.5×, HiDPI aware). The faceplate is deliberately
clean: no screws, no surround plate and no MIDI panel, so the extra height
goes to the treadle. It is a top-down rocker with an exaggerated keystone:
the pressed end is the near/wide end and the raised end recedes and
narrows, with the heel at the bottom and the toe at the top. Drag it up
for the toe or down for the heel (Shift for fine), wheel, or double-click
to reset. Clicking a rotary selector advances it; the MODEL strip prints
the current model name; the ACTIVE lamp sits between MODEL and RANGE. The
MIDI CC/switch, mode, release and heel controls are setup parameters in
the host's parameter list / mod-ui's settings panel, not on the faceplate;
the host's bypass is in the same place.

The modgui's treadle is an **inline SVG** driven by
`modgui/whycry.js` through mod-ui's `modgui:javascript` hook — not a film
strip. The JS receives `start` (initial port values) and `change`
(host/UI/MIDI-mapped value updates), redraws the rim, pad, tilt shadow and
19 converging ribs, and makes the treadle draggable (`set_port_value`).
The static faceplate is still the cairo artwork; the desktop UI renders
the same projection in `Artwork.hpp`, so both move identically. The model
and range selectors, knobs and setup strip remain film strips.

Linux LV2 UIs are `ui:X11UI`; Wayland works through XWayland (LV2 has no
Wayland UI type). The maker line is the **Bitcount Grid Double** wordmark
baked into `BrandPath.hpp` by `tools/gen_brand.py`, so it does not depend
on the font being installed.

## Building

```sh
git submodule update --init --recursive
make                 # LV2 + modgui, VST3, CLAP, JACK standalone in bin/
make test-all        # DSP/MIDI, CLAP, real UI under Xvfb, modgui in Chrome
make cpu             # CPU measurement (60 s in 256-sample blocks)
make install INSTALL_DIR=~/.lv2
make install-all INSTALL_DIR=~/.lv2 VST3_DIR=~/.vst3 CLAP_DIR=~/.clap \
                 BIN_DIR=~/.local/bin
```

`make` needs cairo/X11 for the UI (`libcairo2-dev`, `libx11-dev`); the DSP
and all tests except `test-ui`/`test-modgui` do not. `make dsp` regenerates
`src/whycry.cc` from the Faust source and needs the Guitarix `dsp2cc`;
`make tf` regenerates `plugins/WhyCry/WahCoeffs.hpp` and needs sympy;
`make brand` needs fontTools; `make test-modgui` needs headless Chrome and
PIL. The generated `.cc`, coefficient header, presets and modgui are
checked in, so a build host needs none of those tools.

## Testing

`make test` is a raw-LV2 harness that loads the DSP, writes real MIDI
through the atom sequence port (the way mod-host does) and checks:

- the sweep direction and range for all six models (heel low, toe high);
- the model voicings (Original < Classic, Brit lower still, Bass lowest);
- RANGE and Q behaviour;
- AUTO engage from a treadle CC or a host/UI WAH parameter change, the
  release at heel after RELEASE ms, re-engagement, and GATE/LATCH/ALWAYS;
- exact dry through `lv2:enabled`, silence, 2048 blocks of noise with
  random model/WAH/Q/RANGE, and 44.1/88.2/96/192 kHz.

`make test-clap` loads the CLAP, processes and lists the 12 parameters;
`make test-ui` drives the real UI under Xvfb with XTest (treadle drag, knob
drag/wheel/double-click, selectors, bypass, resizing); `make test-modgui`
renders the modgui in headless Chrome and compares every control with the
cairo artwork; `make test-modgui-js` loads `icon.html` + `whycry.js` in
Chrome, calls the modgui JS with `start` and WAH 0/10, and checks that the
SVG paths change and that the taper reverses (top grows, bottom shrinks).

Measured on an x86-64 host at 48 kHz: **0.041 % of one core** with a static
treadle and **0.055 %** with the treadle moving every block (the circuit
solve and root factoring run per block). That should be roughly 0.3–0.6 %
of a Pi 4 core. The VST3 is a `Fx|Filter|Mono` plugin with one audio in,
one audio out and one MIDI in; Carla discovers it, and the console `jalv`
loads it at 48 kHz / 256 frames.

## Layout

```
whycry/
├── src/whycry.dsp           Faust DSP (sections, clip, level, mix)
├── src/whycry.cc            generated by dsp2cc (checked in)
├── src/whycry.h, wc_glue.h  port enum and the minimal LV2 glue
├── plugins/WhyCry/
│   ├── WahCoeffs.hpp        generated circuit coefficients
│   ├── PluginWhyCry.cpp     DPF wrapper, MIDI engine, cascade solver
│   ├── Artwork.hpp          cairo pedal face + treadle projection
│   ├── UIWhyCry.cpp         scalable UI
│   ├── Presets.hpp          generated preset table
│   └── BrandPath.hpp        baked "dataforte" wordmark
├── presets/whycry.json      preset source of truth
├── tools/gen_tf.py          symbolic circuit solver
├── tools/render_modgui.cpp  modgui images, inline SVG, JS, CSS/TTL
├── tools/gen_presets.py, gen_brand.py
├── tests/wc_test.c          LV2 + MIDI harness
├── tests/wc_cpu.c           CPU measurement
├── tests/modgui_js_check.py treadle SVG/JS check
├── design/treadle-preview.svg  three-state perspective study
└── modgui/                  rendered modgui (checked in, incl. whycry.js)
```

## Deviations and estimates

- **Linear small-signal model.** The transistors are hybrid-pi at the DC
  operating point. Their saturation inside the feedback loop is not solved
  per sample; a symmetric soft clip at about the Q1 collector's usable
  swing approximates it. The inductor core's saturation (the "Fasel"
  effect) is not modelled; the winding resistance is (60 Ω Vox, 28 Ω
  Colorsound).
- **Ideal source.** The input is driven from a low impedance, as a host or
  a buffered pedal does. The V847/Colorsound input loading with a passive
  guitar is therefore not reproduced; the GCB-95 buffer is implicit in the
  same AC network.
- **Pot taper.** The treadle is linear. Most wahs use a near-linear custom
  taper (the Circuit Bench notes say so and explain why the movement
  concentrates in the last quarter toward the toe); the GCB-95 schematic
  labels its pot "log", which we could not resolve against the measured
  feel. The sweep endpoints are the measured ones.
- **Colorsound emitter.** The earliest issue grounds Q1's emitter; that is
  unstable in an ideal linear hybrid-pi model (the real transistor's
  nonlinearity and the inductor loss stabilise it), so the Brit model uses
  the later 100 Ω emitter. The rest of the component set is the traced
  one.
- **Q and RANGE details.** The 535Q's exact switch wiring is not traced;
  the six multipliers are the documented cap values. Its Q pot is about
  1 kΩ; we use 0–4.7 kΩ so the control is audible on all six models.
- **Level trim.** The six models are level-matched at mid-treadle; the
  absolute insertion gain follows the circuit (the input highpass and the
  pot loading cost a few dB, hence LEVEL).
- **MIDI channel.** The plugin is omni; a channel filter was left out to
  keep the faceplate to eleven controls.

## Licence

GPL-2.0-or-later. Copyright (C) 2026 Dataforte. The circuit sources are
listed above; the Faust/DPF structure follows the other Dataforte pedal
plugins.
