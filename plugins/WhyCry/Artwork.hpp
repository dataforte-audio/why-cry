/*
 * Why Cry? - switchless wah artwork, drawn with cairo.
 *
 * Shared by the scalable plugin UI (UIWhyCry.cpp) and by the modgui
 * renderer (tools/render_modgui.cpp).  The modgui's moving treadle is an
 * inline SVG driven by modgui/whycry.js; this header draws the same
 * treadle in cairo (no SVG renderer at runtime) and the static faceplate
 * that both use.
 *
 * The treadle is a top-down rocker with an exaggerated keystone: the
 * pressed end is the near/wide end and the raised end recedes/narrows.
 * The heel is at the bottom, the toe at the top.  The projection is the
 * same trapezoid mapping in cairo and in the JavaScript (see
 * design/treadle-preview.svg for the three-state preview).
 *
 * Copyright (C) 2026 Dataforte
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <cairo.h>
#include <cmath>
#include <cstring>

#include "BrandPath.hpp"

namespace wc_art {

constexpr double W = 320.0;
constexpr double H = 825.0;

// ---- palette ---------------------------------------------------------
struct RGB { double r, g, b; };
constexpr RGB kBodyTop     { 0.145, 0.212, 0.220 };   // deep teal, lit
constexpr RGB kBodyBottom  { 0.050, 0.088, 0.096 };
constexpr RGB kPanelTop    { 0.200, 0.278, 0.288 };
constexpr RGB kPanelBottom { 0.100, 0.152, 0.162 };
constexpr RGB kPlateTop    { 0.228, 0.316, 0.322 };
constexpr RGB kPlateBottom { 0.120, 0.180, 0.188 };
constexpr RGB kCream       { 0.918, 0.878, 0.784 };
constexpr RGB kSoft        { 0.640, 0.686, 0.678 };
constexpr RGB kOrange      { 0.902, 0.455, 0.176 };
constexpr RGB kChrome      { 0.760, 0.775, 0.760 };
constexpr RGB kRubber      { 0.045, 0.055, 0.058 };

// ---- treadle geometry (shared with modgui/whycry.js) -----------------
constexpr double TREAD_CX = 160.0;
constexpr double PAD_TOP = 80.0, PAD_BOT = 372.0;
constexpr double RIM_W = 8.0, RIM_Y = 6.0;
constexpr double PAD_CORNER = 10.0, RIM_CORNER = 12.0;
constexpr double OPEN_TOP = 62.0, OPEN_BOT = 390.0;
constexpr double OPEN_HW_TOP = 106.0, OPEN_HW_BOT = 120.0;
constexpr double PLATE_TOP = 30.0, PLATE_BOT = 420.0;
constexpr double PLATE_HW_TOP = 132.0, PLATE_HW_BOT = 144.0;

// u = 0 heel (bottom wide), u = 1 toe (top wide)
struct TreadleGeom { double top, bot; };
constexpr double PAD_TOP_HW0 = 72.0, PAD_TOP_HWK = 24.0;
constexpr double PAD_BOT_HW0 = 106.0, PAD_BOT_HWK = 16.0;
inline TreadleGeom treadle_geom(double u)
{
    u = u < 0.0 ? 0.0 : (u > 1.0 ? 1.0 : u);
    return { PAD_TOP_HW0 + PAD_TOP_HWK * u, PAD_BOT_HW0 - PAD_BOT_HWK * u };
}

// ---- control layout --------------------------------------------------
enum Kind { kKnob, kTreadle, kSelector, kToggle };

struct Control {
    int    param;
    Kind   kind;
    double x, y;
    double r;
    double w, h;
    double min, max;
    int    positions;
};

enum {
    P_WAH, P_MODEL, P_Q, P_RANGE, P_LEVEL, P_MIX,
    P_CC, P_SW, P_MODE, P_RELEASE, P_HEEL, P_BYPASS, P_COUNT
};

constexpr double BIG_R = 21.0, BIG_BOX = 62.5;
constexpr double SEL_R = 26.0, SEL_BOX = 87.5;
constexpr double SMALL_R = 13.0, SMALL_BOX = 37.5;
constexpr double BYPASS_W = 52.5, BYPASS_H = 15.0;

constexpr Control kControls[] = {
    { P_WAH,    kTreadle,  160.0,     226.0,     0,        240.0, 328.0,  0,  10, 0 },
    { P_MODEL,  kSelector, 75.0,      550.0,     SEL_R,    0,     0,      0,   5, 6 },
    { P_RANGE,  kSelector, 245.0,     550.0,     SEL_R,    0,     0,      0,   5, 6 },
    { P_Q,      kKnob,     75.0,      641.25,    BIG_R,    0,     0,      0,  10, 0 },
    { P_LEVEL,  kKnob,     160.0,     641.25,    BIG_R,    0,     0,      0,  10, 0 },
    { P_MIX,    kKnob,     245.0,     641.25,    BIG_R,    0,     0,      0,  10, 0 },
    { P_CC,     kKnob,     45.0,      761.25,    SMALL_R,  0,     0,      0, 127, 0 },
    { P_SW,     kKnob,     102.5,     761.25,    SMALL_R,  0,     0,      0, 127, 0 },
    { P_MODE,   kSelector, 160.0,     761.25,    SMALL_R,  0,     0,      0,   3, 4 },
    { P_RELEASE,kKnob,     217.5,     761.25,    SMALL_R,  0,     0,      0,2000, 0 },
    { P_HEEL,   kKnob,     275.0,     761.25,    SMALL_R,  0,     0,      0,  10, 0 },
    { P_BYPASS, kToggle,   160.0,     801.25,    0,        BYPASS_W, BYPASS_H, 0, 1, 0 },
};
constexpr int kNumControls = sizeof(kControls) / sizeof(kControls[0]);

constexpr const char* kModelNames[] = {
    "Classic", "Original", "Buffered", "Brit", "Modern", "Bass"
};
constexpr int kNumModels = sizeof(kModelNames) / sizeof(kModelNames[0]);

struct State {
    float value[P_COUNT] = {
        5.0f, 0.0f, 10.0f, 2.0f, 5.0f, 10.0f, 11.0f, 64.0f, 0.0f, 400.0f, 0.5f, 0.0f,
    };
};

// ---- helpers ---------------------------------------------------------
inline void set(cairo_t* cr, const RGB& c, double a = 1.0)
{
    cairo_set_source_rgba(cr, c.r, c.g, c.b, a);
}

inline void rounded_rect(cairo_t* cr, double x, double y, double w, double h,
                         double rtl, double rtr, double rbr, double rbl)
{
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - rtr, y + rtr, rtr, -M_PI / 2, 0);
    cairo_arc(cr, x + w - rbr, y + h - rbr, rbr, 0, M_PI / 2);
    cairo_arc(cr, x + rbl, y + h - rbl, rbl, M_PI / 2, M_PI);
    cairo_arc(cr, x + rtl, y + rtl, rtl, M_PI, 3 * M_PI / 2);
    cairo_close_path(cr);
}

struct Pt { double x, y; };

// Rounded polygon: quadratic corners (converted to the exact cubic in
// cairo), matching the Q commands in the modgui SVG.
inline void rounded_poly(cairo_t* cr, const Pt* p, const int n, const double r)
{
    cairo_new_path(cr);
    for (int i = 0; i < n; ++i) {
        const Pt a = p[i];
        const Pt u = p[(i + n - 1) % n];
        const Pt v = p[(i + 1) % n];
        double d1 = std::hypot(a.x - u.x, a.y - u.y);
        double d2 = std::hypot(v.x - a.x, v.y - a.y);
        if (d1 < 1e-9) d1 = 1.0;
        if (d2 < 1e-9) d2 = 1.0;
        const Pt t1 = { a.x + (u.x - a.x) / d1 * r, a.y + (u.y - a.y) / d1 * r };
        const Pt t2 = { a.x + (v.x - a.x) / d2 * r, a.y + (v.y - a.y) / d2 * r };
        if (i == 0)
            cairo_move_to(cr, t1.x, t1.y);
        else
            cairo_line_to(cr, t1.x, t1.y);
        // exact quadratic p(t) = (1-t)^2 t1 + 2(1-t)t a + t^2 t2
        cairo_curve_to(cr,
                       t1.x + (a.x - t1.x) * 2.0 / 3.0, t1.y + (a.y - t1.y) * 2.0 / 3.0,
                       t2.x + (a.x - t2.x) * 2.0 / 3.0, t2.y + (a.y - t2.y) * 2.0 / 3.0,
                       t2.x, t2.y);
    }
    cairo_close_path(cr);
}

enum Align { kLeft, kCenter, kRight };

inline void text(cairo_t* cr, const char* s, double x, double y, double size,
                 const RGB& c, Align align = kCenter, bool bold = true,
                 const char* family = "DejaVu Sans Condensed",
                 double maxw = 0.0, double fitw = 0.0,
                 cairo_font_slant_t slant = CAIRO_FONT_SLANT_NORMAL)
{
    cairo_save(cr);
    cairo_select_font_face(cr, family, slant,
                           bold ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, size);
    cairo_text_extents_t e;
    cairo_text_extents(cr, s, &e);
    double sx = 1.0;
    if (fitw > 0.0 && e.x_advance > 0.0)
        sx = fitw / e.x_advance;
    else if (maxw > 0.0 && e.x_advance > maxw)
        sx = maxw / e.x_advance;
    const double w = e.x_advance * sx;
    double x0 = x;
    if (align == kCenter) x0 = x - w / 2;
    else if (align == kRight) x0 = x - w;
    cairo_translate(cr, x0, y);
    cairo_scale(cr, sx, 1.0);
    cairo_move_to(cr, 0, 0);
    set(cr, c);
    cairo_show_text(cr, s);
    cairo_restore(cr);
    cairo_new_path(cr);
}

inline double knob_angle(double norm)
{
    const double deg = -150.0 + 300.0 * norm;
    return (deg - 90.0) * M_PI / 180.0;
}

inline cairo_pattern_t* body_gradient()
{
    cairo_pattern_t* g = cairo_pattern_create_linear(0, 0, 0, H);
    cairo_pattern_add_color_stop_rgb(g, 0, kBodyTop.r, kBodyTop.g, kBodyTop.b);
    cairo_pattern_add_color_stop_rgb(g, 1, kBodyBottom.r, kBodyBottom.g, kBodyBottom.b);
    return g;
}

inline cairo_pattern_t* panel_gradient()
{
    cairo_pattern_t* g = cairo_pattern_create_linear(0, 12, 0, H - 12);
    cairo_pattern_add_color_stop_rgb(g, 0, kPanelTop.r, kPanelTop.g, kPanelTop.b);
    cairo_pattern_add_color_stop_rgb(g, 1, kPanelBottom.r, kPanelBottom.g, kPanelBottom.b);
    return g;
}

inline cairo_pattern_t* plate_gradient()
{
    cairo_pattern_t* g = cairo_pattern_create_linear(0, PLATE_TOP, 0, PLATE_BOT);
    cairo_pattern_add_color_stop_rgb(g, 0, kPlateTop.r, kPlateTop.g, kPlateTop.b);
    cairo_pattern_add_color_stop_rgb(g, 1, kPlateBottom.r, kPlateBottom.g, kPlateBottom.b);
    return g;
}

// ---- parts -----------------------------------------------------------
inline void screw(cairo_t* cr, double x, double y, double r)
{
    cairo_new_path(cr);
    cairo_pattern_t* g = cairo_pattern_create_radial(x - r * 0.4, y - r * 0.4, r * 0.1, x, y, r);
    cairo_pattern_add_color_stop_rgb(g, 0, 0.72, 0.74, 0.72);
    cairo_pattern_add_color_stop_rgb(g, 1, 0.24, 0.26, 0.25);
    cairo_arc(cr, x, y, r, 0, 2 * M_PI);
    cairo_set_source(cr, g);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(g);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.6);
    cairo_set_line_width(cr, 0.7);
    cairo_stroke(cr);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.7);
    cairo_set_line_width(cr, r * 0.24);
    cairo_move_to(cr, x - r * 0.6, y - r * 0.12);
    cairo_line_to(cr, x + r * 0.6, y + r * 0.12);
    cairo_move_to(cr, x - r * 0.12, y + r * 0.6);
    cairo_line_to(cr, x + r * 0.12, y - r * 0.6);
    cairo_stroke(cr);
}

inline void knob(cairo_t* cr, double cx, double cy, double r, double norm,
                 bool orange_ring)
{
    const double a = knob_angle(norm);

    cairo_new_path(cr);
    cairo_pattern_t* sh = cairo_pattern_create_radial(cx + r * 0.14, cy + r * 0.18, r * 0.7,
                                                      cx + r * 0.14, cy + r * 0.18, r * 1.3);
    cairo_pattern_add_color_stop_rgba(sh, 0, 0, 0, 0, 0.45);
    cairo_pattern_add_color_stop_rgba(sh, 1, 0, 0, 0, 0.0);
    cairo_arc(cr, cx + r * 0.14, cy + r * 0.18, r * 1.3, 0, 2 * M_PI);
    cairo_set_source(cr, sh);
    cairo_fill(cr);
    cairo_pattern_destroy(sh);

    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, r, 0, 2 * M_PI);
    cairo_pattern_t* sk = cairo_pattern_create_linear(cx - r * 0.8, cy - r, cx + r, cy + r);
    cairo_pattern_add_color_stop_rgb(sk, 0, 0.30, 0.33, 0.33);
    cairo_pattern_add_color_stop_rgb(sk, 0.45, 0.12, 0.14, 0.14);
    cairo_pattern_add_color_stop_rgb(sk, 1, 0.04, 0.05, 0.05);
    cairo_set_source(cr, sk);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(sk);
    if (orange_ring) {
        cairo_set_source_rgba(cr, kOrange.r, kOrange.g, kOrange.b, 0.85);
        cairo_set_line_width(cr, r * 0.07);
    } else {
        cairo_set_source_rgba(cr, 0, 0, 0, 0.85);
        cairo_set_line_width(cr, r * 0.05);
    }
    cairo_stroke(cr);

    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, r * 0.82, 0, 2 * M_PI);
    cairo_pattern_t* f = cairo_pattern_create_radial(cx - r * 0.32, cy - r * 0.38, r * 0.05,
                                                     cx, cy, r * 0.85);
    cairo_pattern_add_color_stop_rgb(f, 0, 0.42, 0.45, 0.44);
    cairo_pattern_add_color_stop_rgb(f, 0.55, 0.16, 0.18, 0.18);
    cairo_pattern_add_color_stop_rgb(f, 1, 0.07, 0.08, 0.08);
    cairo_set_source(cr, f);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(f);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.7);
    cairo_set_line_width(cr, r * 0.03);
    cairo_stroke(cr);

    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_width(cr, r * 0.12);
    set(cr, kCream);
    cairo_move_to(cr, cx + r * 0.18 * cos(a), cy + r * 0.18 * sin(a));
    cairo_line_to(cr, cx + r * 0.96 * cos(a), cy + r * 0.96 * sin(a));
    cairo_stroke(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
}

inline void knob_ticks(cairo_t* cr, double cx, double cy, double r, int count)
{
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_width(cr, 1.2);
    set(cr, kSoft, 0.75);
    for (int i = 0; i < count; ++i) {
        const double n = count > 1 ? i / double(count - 1) : 0.0;
        const double a = knob_angle(n);
        cairo_move_to(cr, cx + (r + 2.5) * cos(a), cy + (r + 2.5) * sin(a));
        cairo_line_to(cr, cx + (r + 5.0) * cos(a), cy + (r + 5.0) * sin(a));
    }
    cairo_stroke(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
}

inline void bypass_thumb(cairo_t* cr, double cx, double cy)
{
    cairo_new_path(cr);
    rounded_rect(cr, cx - 9.0, cy - 5.0, 18.0, 10.0, 4, 4, 4, 4);
    cairo_pattern_t* tg = cairo_pattern_create_linear(cx, cy - 5.0, cx, cy + 5.0);
    cairo_pattern_add_color_stop_rgb(tg, 0, 0.95, 0.92, 0.84);
    cairo_pattern_add_color_stop_rgb(tg, 1, 0.62, 0.59, 0.52);
    cairo_set_source(cr, tg);
    cairo_fill(cr);
    cairo_pattern_destroy(tg);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.45);
    cairo_set_line_width(cr, 0.8);
    cairo_stroke(cr);
}

inline void led(cairo_t* cr, double cx, double cy, bool lit)
{
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, 5.5, 0, 2 * M_PI);
    cairo_set_source_rgb(cr, 0.25, 0.27, 0.26);
    cairo_fill(cr);
    if (lit) {
        cairo_pattern_t* glow = cairo_pattern_create_radial(cx, cy, 2, cx, cy, 13);
        cairo_pattern_add_color_stop_rgba(glow, 0, kOrange.r, kOrange.g, kOrange.b, 0.55);
        cairo_pattern_add_color_stop_rgba(glow, 1, kOrange.r, kOrange.g, kOrange.b, 0.0);
        cairo_arc(cr, cx, cy, 13, 0, 2 * M_PI);
        cairo_set_source(cr, glow);
        cairo_fill(cr);
        cairo_pattern_destroy(glow);
    }
    cairo_pattern_t* g = cairo_pattern_create_radial(cx - 1.2, cy - 1.4, 0.5, cx, cy, 4.2);
    if (lit) {
        cairo_pattern_add_color_stop_rgb(g, 0, 1.0, 0.92, 0.76);
        cairo_pattern_add_color_stop_rgb(g, 0.4, kOrange.r, kOrange.g, kOrange.b);
        cairo_pattern_add_color_stop_rgb(g, 1, 0.45, 0.16, 0.04);
    } else {
        cairo_pattern_add_color_stop_rgb(g, 0, 0.38, 0.26, 0.20);
        cairo_pattern_add_color_stop_rgb(g, 1, 0.13, 0.10, 0.08);
    }
    cairo_arc(cr, cx, cy, 4.2, 0, 2 * M_PI);
    cairo_set_source(cr, g);
    cairo_fill(cr);
    cairo_pattern_destroy(g);
}

// ---- the treadle (cairo twin of modgui/whycry.js) --------------------
inline void treadle(cairo_t* cr, const double u)
{
    const TreadleGeom g = treadle_geom(u);
    const Pt pad[4] = {
        { TREAD_CX - g.top, PAD_TOP },
        { TREAD_CX + g.top, PAD_TOP },
        { TREAD_CX + g.bot, PAD_BOT },
        { TREAD_CX - g.bot, PAD_BOT },
    };
    const Pt rim[4] = {
        { TREAD_CX - g.top - RIM_W, PAD_TOP - RIM_Y + 2.0 },
        { TREAD_CX + g.top + RIM_W, PAD_TOP - RIM_Y + 2.0 },
        { TREAD_CX + g.bot + RIM_W, PAD_BOT + RIM_Y - 2.0 },
        { TREAD_CX - g.bot - RIM_W, PAD_BOT + RIM_Y - 2.0 },
    };

    // rim (chrome ring)
    cairo_new_path(cr);
    rounded_poly(cr, rim, 4, RIM_CORNER);
    cairo_pattern_t* rg = cairo_pattern_create_linear(0, PAD_TOP - RIM_Y, 0, PAD_BOT + RIM_Y);
    cairo_pattern_add_color_stop_rgb(rg, 0, 0.72, 0.77, 0.75);
    cairo_pattern_add_color_stop_rgb(rg, 0.16, 0.36, 0.41, 0.40);
    cairo_pattern_add_color_stop_rgb(rg, 0.72, 0.13, 0.16, 0.16);
    cairo_pattern_add_color_stop_rgb(rg, 1, 0.05, 0.07, 0.07);
    cairo_set_source(cr, rg);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(rg);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.75);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);

    // rubber pad
    cairo_new_path(cr);
    rounded_poly(cr, pad, 4, PAD_CORNER);
    cairo_pattern_t* pg = cairo_pattern_create_linear(0, PAD_TOP, 0, PAD_BOT);
    cairo_pattern_add_color_stop_rgb(pg, 0, 0.070, 0.090, 0.094);
    cairo_pattern_add_color_stop_rgb(pg, 0.5, 0.040, 0.052, 0.055);
    cairo_pattern_add_color_stop_rgb(pg, 1, 0.025, 0.034, 0.036);
    cairo_set_source(cr, pg);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(pg);
    cairo_set_source_rgba(cr, 0.10, 0.12, 0.12, 0.65);
    cairo_set_line_width(cr, 0.8);
    cairo_stroke(cr);

    // tilt shadow: far end dark, near end lifted
    const double lift = std::fabs(u - 0.5) * 2.0;
    if (lift > 0.02) {
        cairo_save(cr);
        rounded_poly(cr, pad, 4, PAD_CORNER);
        cairo_clip(cr);
        const double far = u < 0.5 ? PAD_TOP : PAD_BOT;
        const double near = u < 0.5 ? PAD_BOT : PAD_TOP;
        cairo_pattern_t* sh = cairo_pattern_create_linear(0, far, 0, near);
        cairo_pattern_add_color_stop_rgba(sh, 0, 0, 0, 0, 0.50 * lift);
        cairo_pattern_add_color_stop_rgba(sh, 0.45, 0, 0, 0, 0.0);
        cairo_pattern_add_color_stop_rgba(sh, 1, 1, 1, 1, 0.05 * lift);
        cairo_set_source(cr, sh);
        cairo_paint(cr);
        cairo_pattern_destroy(sh);
        cairo_restore(cr);
    }

    // rubber ribs (vertical in the treadle; they converge with the taper)
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
    for (int i = 0; i < 19; ++i) {
        const double f = -1.0 + 2.0 * i / 18.0;
        const double x1 = TREAD_CX + f * g.top;
        const double x2 = TREAD_CX + f * g.bot;
        cairo_set_source_rgba(cr, 0.016, 0.024, 0.026, 0.95);
        cairo_set_line_width(cr, 2.0);
        cairo_move_to(cr, x1, PAD_TOP - 2.0);
        cairo_line_to(cr, x2, PAD_BOT + 2.0);
        cairo_stroke(cr);
        cairo_set_source_rgba(cr, 0.16, 0.19, 0.19, 0.55);
        cairo_set_line_width(cr, 0.7);
        cairo_move_to(cr, x1 + 1.4, PAD_TOP - 2.0);
        cairo_line_to(cr, x2 + 1.4, PAD_BOT + 2.0);
        cairo_stroke(cr);
    }
}

// ---- layers ----------------------------------------------------------
enum Layer {
    kLayerBody      = 1 << 0,
    kLayerTreadle   = 1 << 1,
    kLayerKnobs     = 1 << 2,
    kLayerSelectors = 1 << 3,
    kLayerToggle    = 1 << 4,
    kLayerLed       = 1 << 5,
    kLayerAll       = 0xff
};

inline double norm(const State& s, int p)
{
    for (const Control& c : kControls)
        if (c.param == p) {
            const double span = c.max - c.min;
            return span > 0.0 ? (s.value[p] - c.min) / span : 0.0;
        }
    return 0.0;
}

inline void draw(cairo_t* cr, const State& s, unsigned layers = kLayerAll)
{
    if (layers & kLayerBody) {
        // enclosure
        cairo_new_path(cr);
        cairo_pattern_t* g = body_gradient();
        rounded_rect(cr, 1, 1, W - 2, H - 2, 12, 12, 12, 12);
        cairo_set_source(cr, g);
        cairo_fill_preserve(cr);
        cairo_pattern_destroy(g);
        cairo_set_source_rgba(cr, 0, 0, 0, 0.6);
        cairo_set_line_width(cr, 1.6);
        cairo_stroke(cr);

        // brushed faceplate
        cairo_new_path(cr);
        rounded_rect(cr, 12, 12, W - 24, H - 24, 8, 8, 8, 8);
        cairo_pattern_t* pg = panel_gradient();
        cairo_set_source(cr, pg);
        cairo_fill_preserve(cr);
        cairo_pattern_destroy(pg);
        cairo_set_source_rgba(cr, 0, 0, 0, 0.45);
        cairo_set_line_width(cr, 1.1);
        cairo_stroke(cr);
        rounded_rect(cr, 14, 14, W - 28, H - 28, 6, 6, 6, 6);
        cairo_set_source_rgba(cr, 1, 1, 1, 0.10);
        cairo_set_line_width(cr, 0.9);
        cairo_stroke(cr);

        // raised treadle plate
        const Pt plate[4] = {
            { TREAD_CX - PLATE_HW_TOP, PLATE_TOP },
            { TREAD_CX + PLATE_HW_TOP, PLATE_TOP },
            { TREAD_CX + PLATE_HW_BOT, PLATE_BOT },
            { TREAD_CX - PLATE_HW_BOT, PLATE_BOT },
        };
        cairo_new_path(cr);
        rounded_poly(cr, plate, 4, 24);
        cairo_pattern_t* plg = plate_gradient();
        cairo_set_source(cr, plg);
        cairo_fill_preserve(cr);
        cairo_pattern_destroy(plg);
        cairo_set_source_rgba(cr, 0, 0, 0, 0.55);
        cairo_set_line_width(cr, 1.2);
        cairo_stroke(cr);
        cairo_new_path(cr);
        rounded_poly(cr, plate, 4, 22);
        cairo_set_source_rgba(cr, 1, 1, 1, 0.20);
        cairo_set_line_width(cr, 0.8);
        cairo_stroke(cr);

        // recessed opening
        const Pt opening[4] = {
            { TREAD_CX - OPEN_HW_TOP, OPEN_TOP },
            { TREAD_CX + OPEN_HW_TOP, OPEN_TOP },
            { TREAD_CX + OPEN_HW_BOT, OPEN_BOT },
            { TREAD_CX - OPEN_HW_BOT, OPEN_BOT },
        };
        cairo_new_path(cr);
        rounded_poly(cr, opening, 4, 16);
        cairo_pattern_t* og = cairo_pattern_create_linear(0, OPEN_TOP, 0, OPEN_BOT);
        cairo_pattern_add_color_stop_rgb(og, 0, 0.020, 0.032, 0.034);
        cairo_pattern_add_color_stop_rgb(og, 1, 0.050, 0.072, 0.076);
        cairo_set_source(cr, og);
        cairo_fill_preserve(cr);
        cairo_pattern_destroy(og);
        cairo_set_source_rgba(cr, 0, 0, 0, 0.8);
        cairo_set_line_width(cr, 1.1);
        cairo_stroke(cr);

        text(cr, "TOE", 160, 54, 7, kSoft, kCenter, true, "DejaVu Sans", 26.0, 0.0);
        text(cr, "HEEL", 160, 406, 7, kSoft, kCenter, true, "DejaVu Sans", 30.0, 0.0);

        // plate screws
        screw(cr, 58, 48, 3.6);
        screw(cr, 262, 48, 3.6);
        screw(cr, 58, 402, 3.6);
        screw(cr, 262, 402, 3.6);

        // model name
        text(cr, "WHY CRY?", 160, 452, 32, kCream, kCenter, true,
             "DejaVu Sans Condensed", 0.0, 250.0);
        text(cr, "SWITCHLESS WAH", 160, 470, 9, kOrange, kCenter, true,
             "DejaVu Sans", 0.0, 176.0);

        // LED bezel and legend
        cairo_new_path(cr);
        cairo_arc(cr, 160, 491.25, 7.5, 0, 2 * M_PI);
        cairo_set_source_rgba(cr, 0, 0, 0, 0.55);
        cairo_fill(cr);
        text(cr, "ACTIVE", 160, 508, 7, kSoft, kCenter, true, "DejaVu Sans", 40.0, 0.0);

        // front panel controls
        knob_ticks(cr, 75.0, 550.0, SEL_R, 6);
        knob_ticks(cr, 245.0, 550.0, SEL_R, 6);
        text(cr, "RANGE", 245.0, 585.0, 8, kCream, kCenter, true, "DejaVu Sans", 62.0, 0.0);

        knob_ticks(cr, 75.0, 641.25, BIG_R, 11);
        knob_ticks(cr, 160.0, 641.25, BIG_R, 11);
        knob_ticks(cr, 245.0, 641.25, BIG_R, 11);
        text(cr, "Q", 75.0, 675.0, 10, kCream, kCenter, true, "DejaVu Sans", 36.0, 0.0);
        text(cr, "LEVEL", 160.0, 675.0, 10, kCream, kCenter, true, "DejaVu Sans", 58.0, 0.0);
        text(cr, "MIX", 245.0, 675.0, 10, kCream, kCenter, true, "DejaVu Sans", 44.0, 0.0);

        // maker line
        set(cr, kCream, 0.90);
        wc_brand::draw(cr, W / 2, 705.0, 19.0);

        // MIDI / switchless setup strip
        cairo_new_path(cr);
        rounded_rect(cr, 18, 720, 284, 93, 8, 8, 8, 8);
        cairo_set_source_rgba(cr, 0.035, 0.070, 0.078, 0.92);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, kOrange.r, kOrange.g, kOrange.b, 0.45);
        cairo_set_line_width(cr, 1.0);
        cairo_stroke(cr);

        text(cr, "MIDI / SWITCHLESS", 160, 736, 8, kOrange, kCenter, true,
             "DejaVu Sans", 132.0, 0.0);

        const int setup[5] = { P_CC, P_SW, P_MODE, P_RELEASE, P_HEEL };
        for (int i = 0; i < 5; ++i)
            for (const Control& c : kControls)
                if (c.param == setup[i] && c.kind == kKnob)
                    knob_ticks(cr, c.x, c.y, c.r, 11);
        knob_ticks(cr, 160.0, 761.25, SMALL_R, 4);

        const char* names[5] = { "CC", "SW", "MODE", "REL", "HEEL" };
        const double xs[5] = { 45.0, 102.5, 160.0, 217.5, 275.0 };
        for (int i = 0; i < 5; ++i)
            text(cr, names[i], xs[i], 786.0, 7, kCream, kCenter, true,
                 "DejaVu Sans", 34.0, 0.0);

        // bypass pill
        cairo_new_path(cr);
        rounded_rect(cr, 160 - BYPASS_W / 2, 801.25 - BYPASS_H / 2, BYPASS_W, BYPASS_H, 7, 7, 7, 7);
        cairo_set_source_rgba(cr, 0.10, 0.16, 0.17, 0.95);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, 1, 1, 1, 0.22);
        cairo_set_line_width(cr, 0.8);
        cairo_stroke(cr);
        text(cr, "BYPASS", 160.0, 803.8, 6.5, kSoft, kCenter, true,
             "DejaVu Sans", 42.0, 0.0);

        // enclosure screws
        screw(cr, 16, 16, 4.0);
        screw(cr, W - 16, 16, 4.0);
        screw(cr, 16, H - 16, 4.0);
        screw(cr, W - 16, H - 16, 4.0);
    }

    if (layers & kLayerTreadle)
        treadle(cr, norm(s, P_WAH));

    if (layers & kLayerKnobs) {
        knob(cr, 75.0, 641.25, BIG_R, norm(s, P_Q), false);
        knob(cr, 160.0, 641.25, BIG_R, norm(s, P_LEVEL), false);
        knob(cr, 245.0, 641.25, BIG_R, norm(s, P_MIX), false);
        knob(cr, 45.0, 761.25, SMALL_R, norm(s, P_CC), false);
        knob(cr, 102.5, 761.25, SMALL_R, norm(s, P_SW), false);
        knob(cr, 217.5, 761.25, SMALL_R, norm(s, P_RELEASE), false);
        knob(cr, 275.0, 761.25, SMALL_R, norm(s, P_HEEL), false);
    }

    if (layers & kLayerSelectors) {
        knob(cr, 75.0, 550.0, SEL_R, norm(s, P_MODEL), true);
        text(cr, "MODEL", 75.0, 585.0, 8, kSoft, kCenter, true, "DejaVu Sans", 62.0, 0.0);
        int mi = static_cast<int>(std::lround(s.value[P_MODEL]));
        mi = mi < 0 ? 0 : (mi >= kNumModels ? kNumModels - 1 : mi);
        text(cr, kModelNames[mi], 75.0, 601.0, 9, kOrange, kCenter, true,
             "DejaVu Sans", 100.0, 0.0);
        knob(cr, 245.0, 550.0, SEL_R, norm(s, P_RANGE), true);
        knob(cr, 160.0, 761.25, SMALL_R, norm(s, P_MODE), true);
    }

    if (layers & kLayerToggle) {
        const bool bypassed = s.value[P_BYPASS] > 0.5f;
        bypass_thumb(cr, 160.0 + (bypassed ? -14.25 : 14.25), 801.25);
    }

    if (layers & kLayerLed)
        led(cr, 160.0, 491.25, s.value[P_BYPASS] < 0.5f);
}

} // namespace wc_art
