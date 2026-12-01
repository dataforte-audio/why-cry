/*
 * Why Cry? - switchless wah artwork, drawn with cairo.
 *
 * Shared by the scalable plugin UI (UIWhyCry.cpp) and by the modgui
 * renderer (tools/render_modgui.cpp), so the desktop GUI and the modgui
 * look the same.  Everything is drawn in a fixed design space of W x H
 * units; callers scale the cairo context.
 *
 * Our own look: a deep teal folded-steel enclosure with cream silkscreen,
 * an orange accent and a wide chrome-framed treadle slot.  The treadle is
 * a position control (heel at the left, toe at the right) because mod-ui's
 * film widget can animate a horizontal marker exactly; the desktop UI
 * drags it horizontally too.  The four corner screws, the rubber-tread
 * slot and the front-panel knobs recall a rocker pedal without copying
 * anyone's trade dress.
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
constexpr double H = 640.0;

// ---- palette ---------------------------------------------------------
struct RGB { double r, g, b; };
constexpr RGB kBodyTop     { 0.145, 0.212, 0.220 };   // deep teal, lit
constexpr RGB kBodyBottom  { 0.062, 0.105, 0.115 };
constexpr RGB kPanelTop    { 0.196, 0.271, 0.282 };
constexpr RGB kPanelBottom { 0.118, 0.176, 0.188 };
constexpr RGB kCream       { 0.918, 0.878, 0.784 };
constexpr RGB kSoft        { 0.640, 0.686, 0.678 };
constexpr RGB kOrange      { 0.902, 0.455, 0.176 };
constexpr RGB kChrome      { 0.760, 0.775, 0.760 };
constexpr RGB kRubber      { 0.055, 0.062, 0.062 };

// ---- control layout --------------------------------------------------
enum Kind { kKnob, kTreadle, kSelector, kToggle };

struct Control {
    int    param;      // DPF parameter index
    Kind   kind;
    double x, y;       // centre
    double r;          // hit radius (knobs, selectors)
    double w, h;       // hit box (treadle, toggle), centred on x, y
    double min, max;
    int    positions;  // selectors
};

// parameter indices (mirrors DistrhoPluginInfo.h)
enum {
    P_WAH, P_MODEL, P_Q, P_RANGE, P_LEVEL, P_MIX,
    P_CC, P_SW, P_MODE, P_RELEASE, P_HEEL, P_BYPASS, P_COUNT
};

// Positions are snapped so every modgui element (centre/box) lands on a
// whole CSS pixel at CSS_SCALE 0.8; tools/render_modgui.cpp refuses
// fractional values.
constexpr double BIG_R = 21.0, BIG_BOX = 62.5;
constexpr double SEL_R = 26.0, SEL_BOX = 87.5;
constexpr double SMALL_R = 13.0, SMALL_BOX = 37.5;
constexpr double TREAD_W = 160.0, TREAD_H = 25.0;
constexpr double TREAD_X = 160.0, TREAD_Y = 110.0;
constexpr double MARKER_Y = 110.0;
constexpr double BYPASS_W = 52.5, BYPASS_H = 15.0;

constexpr Control kControls[] = {
    { P_WAH,    kTreadle,  TREAD_X,   TREAD_Y,   0,        TREAD_W, TREAD_H, 0,  10, 0 },
    { P_MODEL,  kSelector, 75.0,      330.0,     SEL_R,    0,       0,       0,   5, 6 },
    { P_RANGE,  kSelector, 245.0,     330.0,     SEL_R,    0,       0,       0,   5, 6 },
    { P_Q,      kKnob,     75.0,      425.0,     BIG_R,    0,       0,       0,  10, 0 },
    { P_LEVEL,  kKnob,     160.0,     425.0,     BIG_R,    0,       0,       0,  10, 0 },
    { P_MIX,    kKnob,     245.0,     425.0,     BIG_R,    0,       0,       0,  10, 0 },
    { P_CC,     kKnob,     45.0,      557.5,     SMALL_R,  0,       0,       0, 127, 0 },
    { P_SW,     kKnob,     102.5,     557.5,     SMALL_R,  0,       0,       0, 127, 0 },
    { P_MODE,   kSelector, 160.0,     557.5,     SMALL_R,  0,       0,       0,   3, 4 },
    { P_RELEASE,kKnob,     217.5,     557.5,     SMALL_R,  0,       0,       0,2000, 0 },
    { P_HEEL,   kKnob,     275.0,     557.5,     SMALL_R,  0,       0,       0,  10, 0 },
    { P_BYPASS, kToggle,   160.0,     611.25,    0,        BYPASS_W, BYPASS_H, 0,  1, 0 },
};
constexpr int kNumControls = sizeof(kControls) / sizeof(kControls[0]);

// MODEL labels (must match DistrhoPluginInfo.h's enum order)
constexpr const char* kModelNames[] = {
    "Classic", "Original", "Buffered", "Brit", "Modern", "Bass"
};
constexpr int kNumModels = sizeof(kModelNames) / sizeof(kModelNames[0]);

struct State {
    float value[P_COUNT] = {
        5.0f,   // WAH
        0.0f,   // MODEL
        10.0f,  // Q
        2.0f,   // RANGE
        5.0f,   // LEVEL
        10.0f,  // MIX
        11.0f,  // CC
        64.0f,  // SW
        0.0f,   // MODE
        400.0f, // RELEASE
        0.5f,   // HEEL
        0.0f,   // BYPASS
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

// 0..1 -> angle (radians, cairo convention), 7 o'clock .. 5 o'clock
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

// Glossy gunmetal knob with a cream pointer line; the lighting does not
// rotate with the pointer.
inline void knob(cairo_t* cr, double cx, double cy, double r, double norm,
                 bool orange_ring)
{
    const double a = knob_angle(norm);

    // cast shadow
    cairo_new_path(cr);
    cairo_pattern_t* sh = cairo_pattern_create_radial(cx + r * 0.14, cy + r * 0.18, r * 0.7,
                                                      cx + r * 0.14, cy + r * 0.18, r * 1.3);
    cairo_pattern_add_color_stop_rgba(sh, 0, 0, 0, 0, 0.45);
    cairo_pattern_add_color_stop_rgba(sh, 1, 0, 0, 0, 0.0);
    cairo_arc(cr, cx + r * 0.14, cy + r * 0.18, r * 1.3, 0, 2 * M_PI);
    cairo_set_source(cr, sh);
    cairo_fill(cr);
    cairo_pattern_destroy(sh);

    // skirt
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

    // top face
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

    // pointer
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_width(cr, r * 0.12);
    set(cr, kCream);
    cairo_move_to(cr, cx + r * 0.18 * cos(a), cy + r * 0.18 * sin(a));
    cairo_line_to(cr, cx + r * 0.96 * cos(a), cy + r * 0.96 * sin(a));
    cairo_stroke(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
}

// Tick marks around a knob (static layer).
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

// A wide rubber-topped marker for the treadle slot; the frame in the
// modgui strip is TREAD_W x TREAD_H and the marker slides inside it.
inline void treadle_marker(cairo_t* cr, double cx, double cy)
{
    const double w = 30.0, h = 22.0;
    cairo_new_path(cr);
    cairo_pattern_t* g = cairo_pattern_create_linear(cx, cy - h / 2, cx, cy + h / 2);
    cairo_pattern_add_color_stop_rgb(g, 0, 0.30, 0.32, 0.31);
    cairo_pattern_add_color_stop_rgb(g, 0.35, 0.10, 0.11, 0.11);
    cairo_pattern_add_color_stop_rgb(g, 1, 0.03, 0.04, 0.04);
    rounded_rect(cr, cx - w / 2, cy - h / 2, w, h, 5, 5, 5, 5);
    cairo_set_source(cr, g);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(g);
    cairo_set_source_rgba(cr, kChrome.r, kChrome.g, kChrome.b, 0.55);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);

    // rubber ribs
    cairo_set_source_rgba(cr, 1, 1, 1, 0.12);
    cairo_set_line_width(cr, 1.2);
    for (int i = -1; i <= 1; ++i) {
        cairo_move_to(cr, cx + i * 8.0, cy - h / 2 + 4.0);
        cairo_line_to(cr, cx + i * 8.0, cy + h / 2 - 4.0);
    }
    cairo_stroke(cr);
    // orange centre line
    cairo_set_source_rgba(cr, kOrange.r, kOrange.g, kOrange.b, 0.95);
    cairo_set_line_width(cr, 1.8);
    cairo_move_to(cr, cx - w / 2 + 5.0, cy);
    cairo_line_to(cr, cx + w / 2 - 5.0, cy);
    cairo_stroke(cr);
}

// The moving thumb of the small BYPASS toggle (2-frame modgui strip).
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

        // brushed top panel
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

        // treadle slot: chrome frame and rubber pad
        cairo_new_path(cr);
        rounded_rect(cr, 30, 72, 260, 78, 11, 11, 11, 11);
        cairo_pattern_t* cg = cairo_pattern_create_linear(30, 72, 30, 150);
        cairo_pattern_add_color_stop_rgb(cg, 0, 0.78, 0.80, 0.77);
        cairo_pattern_add_color_stop_rgb(cg, 0.5, 0.44, 0.47, 0.45);
        cairo_pattern_add_color_stop_rgb(cg, 1, 0.19, 0.21, 0.20);
        cairo_set_source(cr, cg);
        cairo_fill_preserve(cr);
        cairo_pattern_destroy(cg);
        cairo_set_source_rgba(cr, 0, 0, 0, 0.7);
        cairo_set_line_width(cr, 1.2);
        cairo_stroke(cr);

        cairo_new_path(cr);
        rounded_rect(cr, 36, 78, 248, 66, 8, 8, 8, 8);
        cairo_set_source_rgb(cr, kRubber.r, kRubber.g, kRubber.b);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, 0, 0, 0, 0.8);
        cairo_set_line_width(cr, 1.0);
        cairo_stroke(cr);

        // ribs
        cairo_set_source_rgba(cr, 1, 1, 1, 0.10);
        cairo_set_line_width(cr, 1.3);
        for (int i = 0; i < 6; ++i) {
            const double y = 86.0 + i * 10.0;
            cairo_move_to(cr, 42.0, y);
            cairo_line_to(cr, 278.0, y);
        }
        cairo_stroke(cr);

        text(cr, "WAH", 160, 62, 9, kOrange, kCenter, true, "DejaVu Sans", 60.0, 0.0);
        text(cr, "HEEL", 43, 163, 7, kSoft, kLeft, true, "DejaVu Sans", 30.0, 0.0);
        text(cr, "TOE", 277, 163, 7, kSoft, kRight, true, "DejaVu Sans", 24.0, 0.0);

        // model name
        text(cr, "WHY CRY?", 160, 208, 38, kCream, kCenter, true,
             "DejaVu Sans Condensed", 250.0, 0.0);
        text(cr, "SWITCHLESS WAH", 160, 228, 10, kOrange, kCenter, true,
             "DejaVu Sans", 176.0, 0.0);

        // thin rules
        cairo_set_source_rgba(cr, kCream.r, kCream.g, kCream.b, 0.28);
        cairo_set_line_width(cr, 1.0);
        cairo_move_to(cr, 58, 242); cairo_line_to(cr, W - 58, 242);
        cairo_stroke(cr);

        // LED bezel and legend
        cairo_new_path(cr);
        cairo_arc(cr, 160, 263.75, 7.5, 0, 2 * M_PI);
        cairo_set_source_rgba(cr, 0, 0, 0, 0.55);
        cairo_fill(cr);
        text(cr, "ACTIVE", 160, 282, 7, kSoft, kCenter, true, "DejaVu Sans", 40.0, 0.0);

        // front panel controls
        knob_ticks(cr, 75.0, 330.0, SEL_R, 6);
        knob_ticks(cr, 245.0, 330.0, SEL_R, 6);
        text(cr, "RANGE", 245.0, 370.0, 9, kCream, kCenter, true, "DejaVu Sans", 62.0, 0.0);

        knob_ticks(cr, 75.0, 425.0, BIG_R, 11);
        knob_ticks(cr, 160.0, 425.0, BIG_R, 11);
        knob_ticks(cr, 245.0, 425.0, BIG_R, 11);
        text(cr, "Q", 75.0, 458.0, 10, kCream, kCenter, true, "DejaVu Sans", 36.0, 0.0);
        text(cr, "LEVEL", 160.0, 458.0, 10, kCream, kCenter, true, "DejaVu Sans", 58.0, 0.0);
        text(cr, "MIX", 245.0, 458.0, 10, kCream, kCenter, true, "DejaVu Sans", 44.0, 0.0);

        // maker line
        set(cr, kCream, 0.90);
        wc_brand::draw(cr, W / 2, 490.0, 19.0);

        // MIDI / switchless setup strip
        cairo_new_path(cr);
        rounded_rect(cr, 18, 505, 284, 120, 8, 8, 8, 8);
        cairo_set_source_rgba(cr, 0.035, 0.070, 0.078, 0.92);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, kOrange.r, kOrange.g, kOrange.b, 0.45);
        cairo_set_line_width(cr, 1.0);
        cairo_stroke(cr);

        text(cr, "MIDI / SWITCHLESS", 160, 523, 8, kOrange, kCenter, true,
             "DejaVu Sans", 132.0, 0.0);

        const int setup[5] = { P_CC, P_SW, P_MODE, P_RELEASE, P_HEEL };
        for (int i = 0; i < 5; ++i)
            for (const Control& c : kControls)
                if (c.param == setup[i] && c.kind == kKnob)
                    knob_ticks(cr, c.x, c.y, c.r, 11);
        knob_ticks(cr, 160.0, 557.5, SMALL_R, 4);

        const char* names[5] = { "CC", "SW", "MODE", "REL", "HEEL" };
        const double xs[5] = { 45.0, 102.5, 160.0, 217.5, 275.0 };
        for (int i = 0; i < 5; ++i)
            text(cr, names[i], xs[i], 590.0, 7, kCream, kCenter, true,
                 "DejaVu Sans", 34.0, 0.0);

        // bypass pill
        cairo_new_path(cr);
        rounded_rect(cr, 160 - BYPASS_W / 2, 611.25 - BYPASS_H / 2, BYPASS_W, BYPASS_H, 7, 7, 7, 7);
        cairo_set_source_rgba(cr, 0.10, 0.16, 0.17, 0.95);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, 1, 1, 1, 0.22);
        cairo_set_line_width(cr, 0.8);
        cairo_stroke(cr);
        text(cr, "BYPASS", 160.0, 613.8, 6.5, kSoft, kCenter, true,
             "DejaVu Sans", 42.0, 0.0);

        // corner screws
        screw(cr, 16, 16, 4.0);
        screw(cr, W - 16, 16, 4.0);
        screw(cr, 16, H - 16, 4.0);
        screw(cr, W - 16, H - 16, 4.0);
    }

    if (layers & kLayerTreadle) {
        // marker centre travels 95..225 in the slot
        const double n = std::max(0.0, std::min(1.0, norm(s, P_WAH)));
        treadle_marker(cr, 80.0 + 15.0 + n * 130.0, MARKER_Y);
    }

    if (layers & kLayerKnobs) {
        knob(cr, 75.0, 425.0, BIG_R, norm(s, P_Q), false);
        knob(cr, 160.0, 425.0, BIG_R, norm(s, P_LEVEL), false);
        knob(cr, 245.0, 425.0, BIG_R, norm(s, P_MIX), false);
        knob(cr, 45.0, 557.5, SMALL_R, norm(s, P_CC), false);
        knob(cr, 102.5, 557.5, SMALL_R, norm(s, P_SW), false);
        knob(cr, 217.5, 557.5, SMALL_R, norm(s, P_RELEASE), false);
        knob(cr, 275.0, 557.5, SMALL_R, norm(s, P_HEEL), false);
    }

    if (layers & kLayerSelectors) {
        knob(cr, 75.0, 330.0, SEL_R, norm(s, P_MODEL), true);
        text(cr, "MODEL", 75.0, 368.0, 8, kSoft, kCenter, true, "DejaVu Sans", 62.0, 0.0);
        int mi = static_cast<int>(std::lround(s.value[P_MODEL]));
        mi = mi < 0 ? 0 : (mi >= kNumModels ? kNumModels - 1 : mi);
        text(cr, kModelNames[mi], 75.0, 383.0, 9, kOrange, kCenter, true,
             "DejaVu Sans", 100.0, 0.0);
        knob(cr, 245.0, 330.0, SEL_R, norm(s, P_RANGE), true);
        knob(cr, 160.0, 557.5, SMALL_R, norm(s, P_MODE), true);
    }

    if (layers & kLayerToggle) {
        // thumb right = active (bypass parameter 0); left = bypassed
        const bool bypassed = s.value[P_BYPASS] > 0.5f;
        bypass_thumb(cr, 160.0 + (bypassed ? -14.25 : 14.25), 611.25);
    }

    if (layers & kLayerLed)
        led(cr, 160.0, 263.75, s.value[P_BYPASS] < 0.5f);
}

} // namespace wc_art
