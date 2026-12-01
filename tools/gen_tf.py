#!/usr/bin/env python3
"""
Generate plugins/WhyCry/WahCoeffs.hpp: the small-signal transfer functions
of the inductor wah circuits, solved by symbolic nodal analysis.

Circuits (all are the classic Vox/Thomas two-transistor inductor wah):
  * Vox V847 / Thomas Organ Cry Baby, traced by ElectroSmash
    ("Dunlop CryBaby GCB-95 Circuit Analysis" and "Vox V847 Analysis");
  * Vox Clyde McCoy 1967 values from the Circuit Bench model
    (660 mH inductor, 100 k damping);
  * Dunlop GCB-95 (buffered input, 390 ohm emitter, 82 k bias);
  * Colorsound inductor wah (100 k input, grounded emitter, no damping
    resistor, 100 k/100 k output divider), from the fuzzcentral trace and
    the Circuit Bench Wah-Swell notes;
  * a 535Q-style hot-rod (GCB-95 with the variable-Q at maximum and the
    six-position range switch);
  * a bass-tuned GCB-95 (0.1 uF input, 47 nF sweep cap).

The topology and the explanation of the "variable capacitor" are from
R.G. Keen, "The Technology of Wah Pedals" (geofex.com, 1999).

The network is linear apart from the two transistors, which are modelled
by their hybrid-pi small-signal equivalents at the DC operating point
(beta = 800, Vbe = 0.65 V, 9 V supply).  Every element is included:
the input R/C, Q1's rpi and gm, the collector/emitter loads, the bias
network (AC-grounded by C3), the inductor with its winding resistance,
the damping resistor, R2, the feedback cap C2, the emitter follower Q2
(ideal unity buffer), the 100 k treadle pot, the coupling caps C4/C5 and
the output load.

The transfer function is H(s) = V_out/V_in with the treadle at the
fraction 'a' of its electrical travel (a = 0: wiper at the bottom, no
feedback; a = 1: wiper at the top, maximum feedback and the lowest peak)
and the Q pot adding a series resistance rq in the inductor branch.
H(s) is 5th order; each coefficient is a polynomial in a (degree <= 4)
and linear in rq.  The generator emits the coefficients as compact C++;
the plugin wrapper evaluates them once per block and applies the
bilinear transform itself (the DSP then runs a 5th-order IIR).

Usage:
  tools/gen_tf.py --emit      > plugins/WhyCry/WahCoeffs.hpp
  tools/gen_tf.py --verify    (frequency response / pole radii table)
"""

import sys
import math
import sympy as sp

s = sp.Symbol("s")
a = sp.Symbol("a")
rq = sp.Symbol("rq")

k = 1e3
n = 1e-9
u = 1e-6

BETA = 800.0
VBE = 0.65
VSUP = 9.0

# --------------------------------------------------------------------
# Component sets.  Designators follow the ElectroSmash GCB-95 schematic;
# the V847/Colorsound parts are mapped onto the same positions:
#   R1 input resistor, C1 input cap, R2 1.5k, R3 22k collector,
#   R4 emitter, R5 470k Q2 bias, R6 470k bias feedback, R7 damping,
#   R8 bias divider bottom, C2 sweep cap, C4 wiper coupling,
#   C5 collector coupling, L1 inductor, Rl winding resistance.
# --------------------------------------------------------------------
MODELS = [
    dict(name="Classic",  desc="Vox V847 / Thomas Organ",
         R1=68 * k, C1=10 * n, R4=510, R7=33 * k, R8=100 * k,
         C2=10 * n, L1=0.500, Rl=60.0, Rload=1e12, buf=0),
    dict(name="Original", desc="Clyde McCoy 1967 (660 mH, 100 k damping)",
         R1=68 * k, C1=10 * n, R4=510, R7=100 * k, R8=100 * k,
         C2=10 * n, L1=0.660, Rl=60.0, Rload=1e12, buf=0),
    dict(name="Buffered", desc="Dunlop GCB-95 (buffered, 390 ohm)",
         R1=68 * k, C1=10 * n, R4=390, R7=33 * k, R8=82 * k,
         C2=10 * n, L1=0.500, Rl=60.0, Rload=1e12, buf=1),
    dict(name="Brit",     desc="Colorsound (100 k input, no emitter R, no damping)",
         R1=100 * k, C1=10 * n, R4=100.0, R7=1e12, R8=100 * k,
         C2=10 * n, L1=0.500, Rl=28.0, Rload=200 * k, buf=0),
    dict(name="Modern",   desc="535Q-style hot-rod (Q max, range switch)",
         R1=68 * k, C1=10 * n, R4=390, R7=100 * k, R8=82 * k,
         C2=10 * n, L1=0.500, Rl=60.0, Rload=1e12, buf=1),
    dict(name="Bass",     desc="bass-tuned GCB-95 (0.1 uF in, 47 nF sweep)",
         R1=68 * k, C1=100 * n, R4=390, R7=47 * k, R8=82 * k,
         C2=47 * n, L1=0.500, Rl=60.0, Rload=1e12, buf=1),
]

# Common values
R2 = 1.5 * k
R3 = 22 * k
R5 = 470 * k
R6 = 470 * k
C4 = 220 * n
C5 = 220 * n
RPOT = 100 * k

# Six-position range switch: multipliers on the model's sweep cap C2.
# The 535Q's documented caps are 3.9n .. 47n around the stock 10n.
RANGE_SCALE = [0.39, 0.68, 1.00, 1.50, 2.70, 4.70]
RANGE_DEFAULT = 2

# Q pot: a 1 k series resistance in the inductor branch, wired so that
# clockwise (Q=10) is 0 ohm (sharpest).
RQ_MAX = 4700.0


def dc_point(p, beta=BETA, vbe=VBE, vsup=VSUP):
    """DC operating point of Q1.  At DC the inductor is a short, so N=F
    and R2 carries the base current; C3 grounds N for audio only."""
    Ib = sp.Symbol("Ib")
    Ie = (beta + 1) * Ib
    Ic = beta * Ib
    Ve = p["R4"] * Ie
    Vb = vbe + Ve
    Vc = vsup - Ic * p["R3"]
    Vn = Vb + Ib * p["R2"]
    eq = sp.Eq((Vc - Vn) / p["R6"], Vn / p["R8"] + Ib)
    ib = float(sp.solve(eq, Ib)[0])
    return dict(Ib=ib, Ic=beta * ib, Ie=(beta + 1) * ib,
                Ve=float(Ve.subs(Ib, ib)), Vb=float(Vb.subs(Ib, ib)),
                Vc=float(Vc.subs(Ib, ib)), Vn=float(Vn.subs(Ib, ib)))


def solve_hs(p, c2):
    """Nodal analysis with alpha and rq symbolic; returns (B, A)."""
    dc = dc_point(p)
    gm = dc["Ic"] / 0.02585
    rpi = BETA / gm

    nodes = ["B", "C", "E", "P", "W", "F", "B2"]
    V = {nd: sp.Symbol("V_" + nd) for nd in nodes}
    V["gnd"] = sp.Integer(0)
    V["in"] = sp.Integer(1)
    eqs = {nd: sp.Integer(0) for nd in nodes}

    def two(x, y, Y):
        if x in eqs:
            eqs[x] += Y * (V[x] - V[y])
        if y in eqs:
            eqs[y] += Y * (V[y] - V[x])

    # input: R1 in series with C1 (V847/Colorsound) or the buffered
    # output (GCB-95, same AC network driven from a low impedance)
    two("in", "B", 1 / (p["R1"] + 1 / (s * p["C1"])))
    # Q1 hybrid-pi
    two("B", "E", 1 / rpi)
    eqs["C"] += gm * (V["B"] - V["E"])
    eqs["E"] -= gm * (V["B"] - V["E"])
    # collector and emitter loads; R6 sees AC ground through C3
    two("C", "gnd", 1 / p["R3"])
    two("E", "gnd", 1 / p["R4"] if p["R4"] > 0 else sp.Integer(0))
    two("C", "gnd", 1 / p["R6"])
    # inductor branch: L1 + winding + Q pot, in parallel with R7
    two("F", "gnd", 1 / (s * p["L1"] + p["Rl"] + rq))
    two("F", "gnd", 1 / p["R7"])
    # R2 to the base
    two("F", "B", 1 / p["R2"])
    # feedback cap to the Q2 emitter (ideal follower: E2 = B2)
    two("F", "B2", s * c2)
    # Q2 bias from the collector and the wiper coupling
    two("C", "B2", 1 / p["R5"])
    two("W", "B2", s * p["C4"])
    # collector to the pot top
    two("C", "P", s * p["C5"])
    # treadle pot: P -> (1-a)Rp -> W -> a Rp -> gnd
    two("P", "W", 1 / ((1 - a) * p["RPOT"]))
    two("W", "gnd", 1 / (a * p["RPOT"]))
    # output load at the pot top (Colorsound divider: 100k + 100k)
    two("P", "gnd", 1 / p["Rload"])

    sol = sp.solve(list(eqs.values()), [V[nd] for nd in nodes], dict=True)[0]
    Hs = sp.cancel(sp.together(sol[V["P"]]))
    num, den = sp.fraction(Hs)
    # clear the pot's 1/((1-a)Rp) and 1/(a Rp) denominators
    num = sp.expand(num * a * (1 - a))
    den = sp.expand(den * a * (1 - a))
    BP = sp.Poly(num, s)
    AP = sp.Poly(den, s)
    B = list(reversed(BP.all_coeffs()))
    A = list(reversed(AP.all_coeffs()))
    B += [sp.Integer(0)] * (6 - len(B))
    A += [sp.Integer(0)] * (6 - len(A))
    return [sp.expand(c) for c in B], [sp.expand(c) for c in A]


def split(c):
    """coef = p(a) + rq*q(a); returns the two coefficient lists (a^0..a^4)."""
    P = sp.Poly(c, rq)
    p0 = sp.expand(P.coeff_monomial(1))
    p1 = sp.expand(P.coeff_monomial(rq))
    out = []
    for e in (p0, p1):
        Q = sp.Poly(e, a)
        vals = [sp.expand(Q.coeff_monomial(a**i)) for i in range(5)]
        out.append([float(v) for v in vals])
    return out


def horner(v, x):
    r = 0.0
    for c in reversed(v):
        r = r * x + c
    return r


def ana(Brows, Arows, al, rqv):
    """Evaluate the analog coefficients from the split polynomial table."""
    Bv = [horner(p0, al) + rqv * horner(p1, al) for (p0, p1) in Brows]
    Av = [horner(p0, al) + rqv * horner(p1, al) for (p0, p1) in Arows]
    return Bv, Av


def response(Bv, Av, f):
    jw = 2j * math.pi * f
    num = sum(b * jw**i for i, b in enumerate(Bv))
    den = sum(q * jw**i for i, q in enumerate(Av))
    return num / den


def peak(Bv, Av):
    best_f, best_m = 0.0, -1e9
    for i in range(2000):
        f = 50.0 * (8000.0 / 50.0) ** (i / 1999.0)
        m = abs(response(Bv, Av, f))
        if m > best_m:
            best_m, best_f = m, f
    return best_f, 20 * math.log10(best_m)


def rms_level(Bv, Av):
    fs = [150, 250, 400, 650, 1000, 1600, 2500, 4000]
    e = 0.0
    for f in fs:
        e += abs(response(Bv, Av, f)) ** 2
    return math.sqrt(e / len(fs))


def bilinear_poles(Av, sr):
    """Digital pole radii: map the analog poles through z = (1+s/c)/(1-s/c)
    (numerically stable, unlike expanding the high-order polynomial)."""
    import numpy as np
    c = 2.0 * sr
    r = np.polynomial.polynomial.polyroots([complex(q) for q in Av])
    z = (1 + r / c) / (1 - r / c)
    return [abs(v) for v in z]


def build():
    """Solve every model/range once and return the expressions."""
    table = []
    for mi, p in enumerate(MODELS):
        p = dict(p)
        p["R2"] = R2
        p["R3"] = R3
        p["R5"] = R5
        p["R6"] = R6
        p["C4"] = C4
        p["C5"] = C5
        p["RPOT"] = RPOT
        rows = []
        for ri, sc in enumerate(RANGE_SCALE):
            B, A = solve_hs(p, p["C2"] * sc)
            sb = [[split(c) for c in B], [split(c) for c in A]]
            # common scale so the emitted coefficients are O(1); the ratio
            # B/A (and therefore the response) is unchanged
            mx = max(abs(v) for rows2 in sb for p0, p1 in rows2 for v in p0 + p1)
            if mx > 0:
                sb = [[([v / mx for v in p0], [v / mx for v in p1]) for p0, p1 in rows2]
                      for rows2 in sb]
            rows.append((sb[0], sb[1]))
        table.append(rows)
    return table


def trim_values(table):
    """Level-match the models at the middle treadle (a=0.5, rq=0)."""
    ref = None
    trims = []
    for mi in range(len(MODELS)):
        Bv = []
        Av = []
        for c in table[mi][RANGE_DEFAULT][0]:
            p0, p1 = c
            Bv.append(horner(p0, 0.5))
        for c in table[mi][RANGE_DEFAULT][1]:
            p0, p1 = c
            Av.append(horner(p0, 0.5))
        lvl = rms_level(Bv, Av)
        if ref is None:
            ref = lvl
        trims.append(ref / lvl)
    return trims


def cnum(x):
    return "%.17g" % x


def emit(table, trims):
    out = []
    out.append("""// GENERATED by tools/gen_tf.py -- do not edit by hand.
//
// Small-signal transfer functions of the inductor wah circuits, solved by
// symbolic nodal analysis from the traced schematics (see tools/gen_tf.py
// and README.md).  Each model/range gives a 5th-order H(s) whose
// coefficients are polynomials in the treadle fraction a and linear in the
// Q-pot series resistance rq.  The wrapper evaluates these once per block
// and applies the bilinear transform; the Faust DSP runs the IIR.
//
// Copyright (C) 2026 Dataforte
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

namespace whycry_coeffs {

// Model order: Classic, Original, Buffered, Brit, Modern, Bass.
static constexpr int kModels = %d;
static constexpr int kRanges = %d;

// Analog H(s) = sum(B[i] s^i) / sum(A[i] s^i), ascending powers.
static inline void analog(const int model, const int range,
                          const double a, const double rq,
                          double B[6], double A[6])
{
    double p, q;

    switch (model) {
""" % (len(MODELS), len(RANGE_SCALE)))

    for mi, rows in enumerate(table):
        out.append("    case %d: // %s\n" % (mi, MODELS[mi]["name"]))
        out.append("        switch (range) {\n")
        for ri, (Brows, Arows) in enumerate(rows):
            out.append("        case %d: {\n" % ri)
            for nm, rows2 in (("B", Brows), ("A", Arows)):
                for i, (p0, p1) in enumerate(rows2):
                    # p = ((p4*a + p3)*a + p2)*a + p1)*a + p0
                    out.append("            p = ((((%s)*a + %s)*a + %s)*a + %s)*a + %s;\n"
                               % (cnum(p0[4]), cnum(p0[3]), cnum(p0[2]), cnum(p0[1]), cnum(p0[0])))
                    if any(abs(v) > 0 for v in p1):
                        out.append("            q = ((((%s)*a + %s)*a + %s)*a + %s)*a + %s;\n"
                                   % (cnum(p1[4]), cnum(p1[3]), cnum(p1[2]), cnum(p1[1]), cnum(p1[0])))
                        out.append("            %s[%d] = p + rq*q;\n" % (nm, i))
                    else:
                        out.append("            %s[%d] = p;\n" % (nm, i))
            out.append("        } break;\n")
        out.append("        default: break;\n")
        out.append("        }\n")
        out.append("        break;\n")
    out.append("""    default: break;
    }
}

// Per-model level trim, measured at a=0.5 with the stock range and Q, so
// that switching models does not jump in level (Classic = 1.0).
static inline double trim(const int model)
{
    switch (model) {
""")
    for mi, t in enumerate(trims):
        out.append("    case %d: return %s;\n" % (mi, cnum(t)))
    out.append("""    default: return 1.0;
    }
}

static inline double qResistance(const double q)
{
    // Q 0..10 -> 4.7 k .. 0 ohm series resistance in the inductor branch
    const double qq = q < 0.0 ? 0.0 : (q > 10.0 ? 10.0 : q);
    return (1.0 - qq * 0.1) * 4700.0;
}

static inline double sweepScale(const int range)
{
    switch (range) {
""")
    for ri, sc in enumerate(RANGE_SCALE):
        out.append("    case %d: return %s;\n" % (ri, cnum(sc)))
    out.append("""    default: return 1.0;
    }
}

} // namespace whycry_coeffs
""")
    return "".join(out)


def verify(table, trims):
    print("== model / range sweep (a=0 toe .. a=1 heel, Q=10)")
    for mi, p in enumerate(MODELS):
        Brows, Arows = table[mi][RANGE_DEFAULT]
        dc = dc_point(dict(p, R2=R2, R3=R3, R5=R5, R6=R6, C4=C4, C5=C5, RPOT=RPOT))
        print("%-9s %-52s Vc=%.2f Ic=%.0fuA" % (p["name"], p["desc"], dc["Vc"], dc["Ic"] * 1e6))
        for al in (0.001, 0.02, 0.1, 0.3, 0.5, 0.7, 0.9, 0.98, 0.999):
            Bv, Av = ana(Brows, Arows, al, 0.0)
            f, m = peak(Bv, Av)
            print("    a=%.2f  peak %5.0f Hz  %5.1f dB   trim %.3f" %
                  (al, f, m + 20 * math.log10(trims[mi]), trims[mi]))
    print("== range switch (model, a=0.1 / 0.9)")
    for mi, p in enumerate(MODELS):
        out = []
        for ri in range(len(RANGE_SCALE)):
            Brows, Arows = table[mi][ri]
            f0, _ = peak(*ana(Brows, Arows, 0.1, 0.0))
            f1, _ = peak(*ana(Brows, Arows, 0.9, 0.0))
            out.append("%.2fx:%4.0f-%4.0f" % (RANGE_SCALE[ri], f0, f1))
        print("  %-9s %s" % (p["name"], "  ".join(out)))
    print("== Q pot (model, a=0.3)")
    for mi, p in enumerate(MODELS):
        Brows, Arows = table[mi][RANGE_DEFAULT]
        out = []
        for qv in (0.0, 2.5, 5.0, 7.5, 10.0):
            rqv = (1.0 - qv * 0.1) * RQ_MAX
            f, m = peak(*ana(Brows, Arows, 0.3, rqv))
            out.append("Q%.1f:%5.0fHz/%4.1fdB" % (qv, f, m))
        print("  %-9s %s" % (p["name"], "  ".join(out)))
    print("== pole radii (digital, bilinear, Q=10, a=0.5)")
    for sr in (44100, 48000, 96000, 192000):
        worst = 0.0
        for mi, p in enumerate(MODELS):
            for ri in range(len(RANGE_SCALE)):
                Brows, Arows = table[mi][ri]
                for al in (0.001, 0.05, 0.5, 0.95, 0.999):
                    _, Av = ana(Brows, Arows, al, 0.0)
                    worst = max(worst, max(bilinear_poles(Av, sr)))
        print("  SR %6d  max |z| = %.4f%s" % (sr, worst, "  OK" if worst < 1.0 else "  UNSTABLE"))


def main():
    table = build()
    trims = trim_values(table)
    if "--verify" in sys.argv:
        verify(table, trims)
    else:
        sys.stdout.write(emit(table, trims))


if __name__ == "__main__":
    main()
