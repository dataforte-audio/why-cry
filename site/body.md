The classic two-transistor inductor wah, solved by nodal analysis rather
than approximated: the hybrid-pi input stage, the inductor with its winding
resistance, the treadle pot, the feedback capacitor and the followers produce a
fifth-order response that is factored into one biquad and three first-order
sections. The wrapper recomputes the coefficients once per block and the Faust
DSP runs the cascade. (A direct-form fifth-order IIR loses the tiny DC
denominator in float coefficients and integrates at 48 kHz — don't go back.)

The treadle is a MIDI CC (default 11). AUTO engages when the pedal moves and
bypasses when it has been parked at the heel for RELEASE milliseconds; GATE,
LATCH and ALWAYS modes cover the other controller conventions. MODEL selects
one of six traced circuits, RANGE scales the sweep capacitor in six steps
(position 3 is stock) and Q moves the inductor branch's series resistance from
4.7 kΩ to 0.

## Deviations

The model is linear, with an output soft clip approximating Q1's collector
headroom — no transistor saturation inside the loop and no inductor core
saturation. The source is ideal, so the input loading of a passive guitar is
not reproduced, and the treadle taper is linear between measured endpoints.
The 535Q's exact switch wiring is untraced. The README lists all of it.
