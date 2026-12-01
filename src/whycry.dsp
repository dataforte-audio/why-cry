declare id "whycry";
declare name "Why Cry?";
declare category "Filter";
declare author "Dataforte";
declare license "GPL-2.0-or-later";
declare description "Switchless inductor wah: six traced 1960s-2000s inductor-wah component sets (the original low-impedance circuit, a high-Q 660 mH variant, a buffered 1980s version, a British low-damping variant, a modern hot-rod with a Q control and a six-position range switch, and a bass tuning), swept by MIDI CC with automatic heel-down bypass. The linear circuit is solved by symbolic nodal analysis in tools/gen_tf.py; the DPF wrapper evaluates the 5th-order H(s), factors it into one biquad and three first-order sections and writes the section coefficients here each block.";

import("stdfaust.lib");

// ====================================================================
//  Filter coefficients
// ====================================================================
// These fourteen controls are written by the DPF wrapper (not host
// parameters): the biquad b0,b1,b2,a1,a2 followed by three first-order
// sections (b0,b1,a1 each), all normalized to a0 = 1.  The cascade is
// used instead of a direct-form 5th-order IIR because the circuit's
// transfer has a very small DC denominator that float coefficients
// cannot represent in one high-order section.
c0  = hslider("c0",  1, -1e30, 1e30, 0.000001);
c1  = hslider("c1",  0, -1e30, 1e30, 0.000001);
c2  = hslider("c2",  0, -1e30, 1e30, 0.000001);
c3  = hslider("c3",  0, -1e30, 1e30, 0.000001);
c4  = hslider("c4",  0, -1e30, 1e30, 0.000001);
c5  = hslider("c5",  1, -1e30, 1e30, 0.000001);
c6  = hslider("c6",  0, -1e30, 1e30, 0.000001);
c7  = hslider("c7",  0, -1e30, 1e30, 0.000001);
c8  = hslider("c8",  1, -1e30, 1e30, 0.000001);
c9  = hslider("c9",  0, -1e30, 1e30, 0.000001);
c10 = hslider("c10", 0, -1e30, 1e30, 0.000001);
c11 = hslider("c11", 1, -1e30, 1e30, 0.000001);
c12 = hslider("c12", 0, -1e30, 1e30, 0.000001);
c13 = hslider("c13", 0, -1e30, 1e30, 0.000001);

// ====================================================================
//  Controls
// ====================================================================
// LEVEL: output trim, 5 = unity, 0..10 = -18..+18 dB.
level = hslider("level[name:LEVEL]", 5.0, 0.0, 10.0, 0.01) : si.smooth(0.999);
// MIX: dry/wet, 10 = the stock pedal (no clean blend).
mix   = hslider("mix[name:MIX]", 10.0, 0.0, 10.0, 0.01) : si.smooth(0.999);

// ====================================================================
//  Sections (direct-form II transposed)
// ====================================================================
biquad(x) = (step ~ (_, _))(x) : (!, !, _)
with {
    step(s1, s2, x) = (n1, n2, y)
    with {
        y  = c0*x + s1;
        n1 = c1*x - c3*y + s2;
        n2 = c2*x - c4*y;
    };
};

one1(x) = (step ~ (_))(x) : (!, _)
with {
    step(s1, x) = (n1, y)
    with {
        y  = c5*x + s1;
        n1 = c6*x - c7*y;
    };
};

one2(x) = (step ~ (_))(x) : (!, _)
with {
    step(s1, x) = (n1, y)
    with {
        y  = c8*x + s1;
        n1 = c9*x - c10*y;
    };
};

one3(x) = (step ~ (_))(x) : (!, _)
with {
    step(s1, x) = (n1, y)
    with {
        y  = c11*x + s1;
        n1 = c12*x - c13*y;
    };
};

// ====================================================================
//  Output stage
// ====================================================================
// The Q1 collector runs out of headroom on hot pickups.  The linear
// model is followed by a symmetric soft clip at about the collector's
// usable swing; this is an approximation of the transistor saturation
// (the real nonlinearity sits inside the feedback loop, see README).
VCLIP = 1.6;
clip(x) = x / sqrt(sqrt(1.0 + pow(abs(x)/VCLIP, 4)));

process(x) = y
with {
    m = mix / 10.0;
    g = ba.db2linear((level - 5.0) * 3.6);
    w = x : biquad : one1 : one2 : one3 : clip;
    y = (x + m * (w - x)) * g;
};
