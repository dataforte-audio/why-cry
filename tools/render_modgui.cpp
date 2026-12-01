/*
 * Renders the modgui for Why Cry? from the cairo artwork, and generates
 * the inline treadle SVG / its JavaScript driver.
 *
 *   render_modgui <outdir>            modgui images, icon.html, stylesheet.css,
 *                                     whycry.js and modgui.ttl
 *   render_modgui --preview <file> [scale [v0 v1 ...]]
 *                                     full pedal; optional parameter values
 *                                     in parameter order (default: defaults)
 *
 * The moving treadle is an inline SVG driven by modgui/whycry.js through
 * mod-ui's modgui:javascript hook.  The static faceplate (pedal.png) has
 * the treadle opening; the SVG supplies the rim, pad, shadow and ribs at
 * the current WAH value.  cairo draws the same geometry in the native UI.
 *
 * Copyright (C) 2026 Dataforte
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "../plugins/WhyCry/Artwork.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>

using namespace wc_art;

static constexpr double CSS_SCALE = 0.8;
static constexpr double IMG_SCALE = 2.0;
static constexpr int KNOB_FRAMES = 61;
static constexpr double LED_BOX = 25.0;
static constexpr int RIBS = 19;

static bool g_fractional = false;

static std::string px(double design)
{
    const double v = design * CSS_SCALE;
    if (std::fabs(v - std::round(v)) > 1e-6) {
        std::fprintf(stderr, "error: CSS value %g px is not a whole pixel\n", v);
        g_fractional = true;
    }
    char b[32];
    std::snprintf(b, sizeof b, "%gpx", design * CSS_SCALE);
    return b;
}

static std::string place(double x, double y, double w, double h)
{
    return "left: " + px(x - w / 2) + "; top: " + px(y - h / 2) +
           "; width: " + px(w) + "; height: " + px(h) + ";";
}

static std::string place_box(double l, double t, double w, double h)
{
    return "left: " + px(l) + "; top: " + px(t) +
           "; width: " + px(w) + "; height: " + px(h) + ";";
}

static std::string film(const char* img, int frames, double w, double h)
{
    return std::string("background-image: url(/resources/") + img +
           "{{{ns}}}); background-repeat: no-repeat; background-size: " +
           px(w * frames) + " " + px(h) + ";";
}

static std::string num(double v)
{
    char b[32];
    std::snprintf(b, sizeof b, "%g", v);
    return b;
}

static std::string svg_round_poly(const Pt* p, int n, double r)
{
    std::string d;
    char b[160];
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
        std::snprintf(b, sizeof b, "%c%.2f %.2f ", i == 0 ? 'M' : 'L', t1.x, t1.y);
        d += b;
        std::snprintf(b, sizeof b, "Q%.2f %.2f %.2f %.2f ", a.x, a.y, t2.x, t2.y);
        d += b;
    }
    d += "Z";
    return d;
}

static void treadle_points(double u, Pt pad[4], Pt rim[4])
{
    const TreadleGeom g = treadle_geom(u);
    pad[0] = { TREAD_CX - g.top, PAD_TOP };
    pad[1] = { TREAD_CX + g.top, PAD_TOP };
    pad[2] = { TREAD_CX + g.bot, PAD_BOT };
    pad[3] = { TREAD_CX - g.bot, PAD_BOT };
    rim[0] = { TREAD_CX - g.top - RIM_W, PAD_TOP - RIM_Y + 2.0 };
    rim[1] = { TREAD_CX + g.top + RIM_W, PAD_TOP - RIM_Y + 2.0 };
    rim[2] = { TREAD_CX + g.bot + RIM_W, PAD_BOT + RIM_Y - 2.0 };
    rim[3] = { TREAD_CX - g.bot - RIM_W, PAD_BOT + RIM_Y - 2.0 };
}

static std::string treadle_svg(double u)
{
    Pt pad[4], rim[4];
    treadle_points(u, pad, rim);
    const TreadleGeom g = treadle_geom(u);
    const std::string pd = svg_round_poly(pad, 4, PAD_CORNER);
    const std::string rd = svg_round_poly(rim, 4, RIM_CORNER);

    std::string s;
    s += "<svg class=\"wc-treadle\" viewBox=\"25 40 270 375\" "
         "xmlns=\"http://www.w3.org/2000/svg\">\n";
    s += "  <defs>\n"
         "    <linearGradient id=\"wcRim\" x1=\"0\" y1=\"0\" x2=\"0\" y2=\"1\">\n"
         "      <stop offset=\"0\" stop-color=\"#b8c5c1\"/><stop offset=\".16\" stop-color=\"#5a6663\"/>\n"
         "      <stop offset=\".72\" stop-color=\"#232b2b\"/><stop offset=\"1\" stop-color=\"#0b1011\"/>\n"
         "    </linearGradient>\n"
         "    <linearGradient id=\"wcPad\" x1=\"0\" y1=\"0\" x2=\"0\" y2=\"1\">\n"
         "      <stop offset=\"0\" stop-color=\"#12181a\"/><stop offset=\".5\" stop-color=\"#0a0e0f\"/>\n"
         "      <stop offset=\"1\" stop-color=\"#06090a\"/>\n"
         "    </linearGradient>\n"
         "    <linearGradient id=\"wcShadeTop\" x1=\"0\" y1=\"0\" x2=\"0\" y2=\"1\">\n"
         "      <stop offset=\"0\" stop-color=\"#000\" stop-opacity=\".55\"/>\n"
         "      <stop offset=\".45\" stop-color=\"#000\" stop-opacity=\"0\"/>\n"
         "      <stop offset=\"1\" stop-color=\"#fff\" stop-opacity=\".06\"/>\n"
         "    </linearGradient>\n"
         "    <linearGradient id=\"wcShadeBottom\" x1=\"0\" y1=\"0\" x2=\"0\" y2=\"1\">\n"
         "      <stop offset=\"0\" stop-color=\"#fff\" stop-opacity=\".06\"/>\n"
         "      <stop offset=\".55\" stop-color=\"#000\" stop-opacity=\"0\"/>\n"
         "      <stop offset=\"1\" stop-color=\"#000\" stop-opacity=\".55\"/>\n"
         "    </linearGradient>\n"
         "  </defs>\n";
    s += "  <path class=\"wc-rim\" d=\"" + rd + "\" fill=\"url(#wcRim)\" "
         "stroke=\"#020404\" stroke-width=\"1\"/>\n";
    s += "  <path class=\"wc-pad\" d=\"" + pd + "\" fill=\"url(#wcPad)\" "
         "stroke=\"#1d2427\" stroke-width=\".8\"/>\n";
    s += "  <path class=\"wc-shade\" d=\"" + pd + "\" fill=\"url(#wcShadeTop)\" opacity=\"0\"/>\n";
    s += "  <g class=\"wc-ribs\" stroke-linecap=\"butt\">\n";
    for (int i = 0; i < RIBS; ++i) {
        const double f = -1.0 + 2.0 * i / (RIBS - 1);
        const double x1 = TREAD_CX + f * g.top;
        const double x2 = TREAD_CX + f * g.bot;
        char b[256];
        std::snprintf(b, sizeof b,
                      "    <line class=\"wc-rib\" x1=\"%.2f\" y1=\"%.1f\" x2=\"%.2f\" y2=\"%.1f\" "
                      "stroke=\"#040607\" stroke-width=\"2\"/>\n"
                      "    <line class=\"wc-rib-hi\" x1=\"%.2f\" y1=\"%.1f\" x2=\"%.2f\" y2=\"%.1f\" "
                      "stroke=\"#2a3134\" stroke-opacity=\".55\" stroke-width=\".7\"/>\n",
                      x1, PAD_TOP - 2.0, x2, PAD_BOT + 2.0,
                      x1 + 1.4, PAD_TOP - 2.0, x2 + 1.4, PAD_BOT + 2.0);
        s += b;
    }
    s += "  </g>\n</svg>\n";
    return s;
}

static std::string treadle_js()
{
    const std::string cx = num(TREAD_CX), pt = num(PAD_TOP), pb = num(PAD_BOT);
    const std::string rw = num(RIM_W), ry = num(RIM_Y);
    const std::string pc = num(PAD_CORNER), rc = num(RIM_CORNER);
    const std::string a = num(PAD_TOP_HW0), b = num(PAD_TOP_HWK);
    const std::string c = num(PAD_BOT_HW0), d = num(PAD_BOT_HWK);

    std::string js = "(function(event, funcs) {\n";
    js += "  var root = event && event.icon ? (event.icon[0] || event.icon) : null;\n";
    js += "  if (!root || !root.querySelector) return;\n";
    js += "  var svg = root.querySelector('.wc-treadle');\n";
    js += "  if (!svg) return;\n";
    js += "  var rim = svg.querySelector('.wc-rim'), pad = svg.querySelector('.wc-pad');\n";
    js += "  var shade = svg.querySelector('.wc-shade');\n";
    js += "  var ribs = svg.querySelectorAll('.wc-rib');\n";
    js += "  var his = svg.querySelectorAll('.wc-rib-hi');\n";
    js += "  var CX=" + cx + ", PAD_TOP=" + pt + ", PAD_BOT=" + pb + ";\n";
    js += "  var RIM_W=" + rw + ", RIM_Y=" + ry + ", PAD_CORNER=" + pc + ", RIM_CORNER=" + rc + ";\n";
    js += "  var T0=" + a + ", TK=" + b + ", B0=" + c + ", BK=" + d + ";\n";
    js += R"JS(
  function clamp(x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }
  function widths(u) { u = clamp(u); return [T0 + TK*u, B0 - BK*u]; }
  function rp(pts, r) {
    var d = [], i, n = pts.length;
    for (i = 0; i < n; ++i) {
      var a = pts[i], u = pts[(i+n-1)%n], v = pts[(i+1)%n];
      var d1 = Math.sqrt((a[0]-u[0])*(a[0]-u[0]) + (a[1]-u[1])*(a[1]-u[1])) || 1;
      var d2 = Math.sqrt((v[0]-a[0])*(v[0]-a[0]) + (v[1]-a[1])*(v[1]-a[1])) || 1;
      var t1 = [a[0] + (u[0]-a[0])/d1*r, a[1] + (u[1]-a[1])/d1*r];
      var t2 = [a[0] + (v[0]-a[0])/d2*r, a[1] + (v[1]-a[1])/d2*r];
      d.push((i ? 'L' : 'M') + t1[0].toFixed(2) + ' ' + t1[1].toFixed(2));
      d.push('Q' + a[0].toFixed(2) + ' ' + a[1].toFixed(2) + ' ' + t2[0].toFixed(2) + ' ' + t2[1].toFixed(2));
    }
    return d.join('') + 'Z';
  }
  function padD(u) {
    var w = widths(u), top = w[0], bot = w[1];
    return rp([[CX-top,PAD_TOP],[CX+top,PAD_TOP],[CX+bot,PAD_BOT],[CX-bot,PAD_BOT]], PAD_CORNER);
  }
  function rimD(u) {
    var w = widths(u), top = w[0] + RIM_W, bot = w[1] + RIM_W;
    return rp([[CX-top,PAD_TOP-RIM_Y+2],[CX+top,PAD_TOP-RIM_Y+2],
               [CX+bot,PAD_BOT+RIM_Y-2],[CX-bot,PAD_BOT+RIM_Y-2]], RIM_CORNER);
  }
  function render(u) {
    u = clamp(u);
    var w = widths(u), pd = padD(u), rd = rimD(u);
    pad.setAttribute('d', pd);
    rim.setAttribute('d', rd);
    shade.setAttribute('d', pd);
    shade.setAttribute('fill', u < 0.5 ? 'url(#wcShadeTop)' : 'url(#wcShadeBottom)');
    shade.setAttribute('opacity', Math.min(1, Math.abs(u - 0.5) * 2));
    for (var i = 0; i < ribs.length; ++i) {
      var f = -1 + 2*i/(ribs.length-1);
      var x1 = CX + f*w[0], x2 = CX + f*w[1];
      ribs[i].setAttribute('x1', x1.toFixed(2)); ribs[i].setAttribute('x2', x2.toFixed(2));
      if (i < his.length) {
        his[i].setAttribute('x1', (x1+1.4).toFixed(2));
        his[i].setAttribute('x2', (x2+1.4).toFixed(2));
      }
    }
    svg.setAttribute('data-top', w[0].toFixed(2));
    svg.setAttribute('data-bot', w[1].toFixed(2));
  }
  function pointerU(e) {
    try {
      var pt = svg.createSVGPoint();
      pt.x = e.clientX; pt.y = e.clientY;
      var p = pt.matrixTransform(svg.getScreenCTM().inverse());
      return clamp((PAD_BOT - p.y) / (PAD_BOT - PAD_TOP));
    } catch (_) { return 0.5; }
  }
  function drag(e) {
    var u = pointerU(e);
    render(u);
    if (funcs && funcs.set_port_value) funcs.set_port_value('wah', u * 10);
  }
  svg.addEventListener('pointerdown', function(e) {
    e.stopPropagation(); e.preventDefault();
    try { svg.setPointerCapture(e.pointerId); } catch (_) {}
    svg._drag = true; drag(e);
  });
  svg.addEventListener('pointermove', function(e) {
    if (svg._drag) { e.stopPropagation(); drag(e); }
  });
  svg.addEventListener('pointerup', function(e) {
    svg._drag = false;
    try { svg.releasePointerCapture(e.pointerId); } catch (_) {}
  });
  svg.addEventListener('pointercancel', function() { svg._drag = false; });

  if (event.type === 'start') {
    var v = 5;
    if (event.ports) {
      for (var i = 0; i < event.ports.length; ++i)
        if (event.ports[i].symbol === 'wah') v = event.ports[i].value;
    }
    render(v / 10);
  } else if (event.type === 'change' && event.symbol === 'wah') {
    render(event.value / 10);
  }
}))JS";
    return js;
}

static bool write_text(const std::string& path, const std::string& body)
{
    std::ofstream f(path);
    f << body;
    std::printf("wrote %s\n", path.c_str());
    return bool(f);
}

static const char* kJacks = R"(    <div class="mod-pedal-input">
        {{#effect.ports.audio.input}}
        <div class="mod-input mod-input-disconnected" title="{{name}}" mod-role="input-audio-port" mod-port-symbol="{{symbol}}">
            <div class="mod-pedal-input-image"></div>
        </div>
        {{/effect.ports.audio.input}}
    </div>
    <div class="mod-pedal-output">
        {{#effect.ports.audio.output}}
        <div class="mod-output mod-output-disconnected" title="{{name}}" mod-role="output-audio-port" mod-port-symbol="{{symbol}}">
            <div class="mod-pedal-output-image"></div>
        </div>
        {{/effect.ports.audio.output}}
    </div>
)";

static bool write_modgui_text(const std::string& dir)
{
    struct Port { const char* cls; const char* sym; };
    const Port knobs[] = {
        { "wc-range",  "range" },
        { "wc-q",      "q" },
        { "wc-level",  "level" },
        { "wc-mix",    "mix" },
        { "wc-cc",     "midi_cc" },
        { "wc-sw",     "midi_sw" },
        { "wc-mode",   "midi_mode" },
        { "wc-rel",    "release" },
        { "wc-heel",   "heel" },
    };

    std::string html =
        "<div class=\"mod-pedal wc-pedal\">\n"
        "    <div mod-role=\"drag-handle\" class=\"mod-drag-handle\"></div>\n";
    html += treadle_svg(0.5);
    html +=
        "    <div class=\"wc-model\" mod-role=\"input-control-port\" mod-port-symbol=\"model\" mod-widget=\"film\"></div>\n";
    for (const Port& p : knobs)
        html += std::string("    <div class=\"") + p.cls +
                "\" mod-role=\"input-control-port\" mod-port-symbol=\"" + p.sym +
                "\" mod-widget=\"film\"></div>\n";
    html +=
        "    <div class=\"wc-led mod-light\" mod-role=\"bypass-light\"></div>\n"
        "    <div class=\"wc-bypass\" mod-role=\"input-control-port\" mod-port-symbol=\"lv2_enabled\" mod-widget=\"film\"></div>\n";
    html += kJacks;
    html += "</div>\n";

    std::string css = "/* generated by tools/render_modgui.cpp from Artwork.hpp -- do not edit */\n";
    css += ".wc-pedal { position: relative; width: " + px(W) + "; height: " + px(H) +
           "; background-image: url(/resources/pedal.png{{{ns}}}); background-size: " +
           px(W) + " " + px(H) + "; background-repeat: no-repeat; }\n";
    css += ".wc-pedal .wc-treadle { position: absolute; " + place_box(25.0, 40.0, 270.0, 375.0) +
           " z-index: 21; pointer-events: all; touch-action: none; cursor: ns-resize; }\n";
    css += ".wc-pedal .wc-model, .wc-pedal .wc-range, .wc-pedal .wc-q, .wc-pedal .wc-level,"
           " .wc-pedal .wc-mix, .wc-pedal .wc-cc, .wc-pedal .wc-sw, .wc-pedal .wc-mode,"
           " .wc-pedal .wc-rel, .wc-pedal .wc-heel, .wc-pedal .wc-led, .wc-pedal .wc-bypass"
           " { position: absolute; cursor: pointer; z-index: 21; }\n";

    // MODEL strip includes the current name below the knob
    css += ".wc-pedal .wc-model { " + place(75.0, 555.0, 110.0, 100.0) +
           " " + film("model.png", 6, 110.0, 100.0) + " }\n";
    css += ".wc-pedal .wc-range { " + place(245.0, 550.0, SEL_BOX, SEL_BOX) +
           " " + film("sel6.png", 6, SEL_BOX, SEL_BOX) + " }\n";
    css += ".wc-pedal .wc-q { " + place(75.0, 641.25, BIG_BOX, BIG_BOX) +
           " " + film("knob.png", KNOB_FRAMES, BIG_BOX, BIG_BOX) + " }\n";
    css += ".wc-pedal .wc-level { " + place(160.0, 641.25, BIG_BOX, BIG_BOX) +
           " " + film("knob.png", KNOB_FRAMES, BIG_BOX, BIG_BOX) + " }\n";
    css += ".wc-pedal .wc-mix { " + place(245.0, 641.25, BIG_BOX, BIG_BOX) +
           " " + film("knob.png", KNOB_FRAMES, BIG_BOX, BIG_BOX) + " }\n";

    const double sx[4] = { 45.0, 102.5, 217.5, 275.0 };
    const char* scls[4] = { "wc-cc", "wc-sw", "wc-rel", "wc-heel" };
    for (int i = 0; i < 4; ++i)
        css += std::string(".wc-pedal .") + scls[i] + " { " +
               place(sx[i], 761.25, SMALL_BOX, SMALL_BOX) + " " +
               film("knob_small.png", KNOB_FRAMES, SMALL_BOX, SMALL_BOX) + " }\n";
    css += ".wc-pedal .wc-mode { " + place(160.0, 761.25, SMALL_BOX, SMALL_BOX) +
           " " + film("sel4.png", 4, SMALL_BOX, SMALL_BOX) + " }\n";

    css += ".wc-pedal .wc-led.mod-light { " + place(160.0, 491.25, LED_BOX, LED_BOX) +
           " " + film("led.png", 2, LED_BOX, LED_BOX) + " }\n";
    css += ".wc-pedal .wc-led.mod-light.on { background-position: -" + px(LED_BOX) + " 0px; }\n";
    css += ".wc-pedal .wc-bypass { " + place(160.0, 801.25, BYPASS_W, BYPASS_H) +
           " " + film("bypass.png", 2, BYPASS_W, BYPASS_H) + " }\n";
    css += ".wc-pedal .mod-pedal-input, .wc-pedal .mod-pedal-output { top: " + px(190.0) + "; }\n";

    const std::string ttl =
        "@prefix modgui: <http://moddevices.com/ns/modgui#> .\n"
        "@prefix lv2:    <http://lv2plug.in/ns/lv2core#> .\n\n"
        "<http://dataforte.net/plugins/whycry>\n"
        "    modgui:gui [\n"
        "        modgui:resourcesDirectory <modgui> ;\n"
        "        modgui:iconTemplate <modgui/icon.html> ;\n"
        "        modgui:stylesheet <modgui/stylesheet.css> ;\n"
        "        modgui:javascript <modgui/whycry.js> ;\n"
        "        modgui:screenshot <modgui/screenshot.png> ;\n"
        "        modgui:thumbnail <modgui/thumbnail.png> ;\n"
        "        modgui:brand \"Dataforte\" ;\n"
        "        modgui:label \"Why Cry?\" ;\n"
        "    ] .\n";

    return write_text(dir + "/icon.html", html) &&
           write_text(dir + "/stylesheet.css", css) &&
           write_text(dir + "/whycry.js", treadle_js()) &&
           write_text(dir + "/modgui.ttl", ttl);
}

static bool save(cairo_surface_t* s, const std::string& path)
{
    if (cairo_surface_write_to_png(s, path.c_str()) != CAIRO_STATUS_SUCCESS) {
        std::fprintf(stderr, "cannot write %s\n", path.c_str());
        return false;
    }
    std::printf("wrote %s (%dx%d)\n", path.c_str(),
                cairo_image_surface_get_width(s), cairo_image_surface_get_height(s));
    return true;
}

static cairo_surface_t* surface(double w, double h, double scale, cairo_t** cr)
{
    cairo_surface_t* s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32,
                                                    (int)std::lround(w * scale),
                                                    (int)std::lround(h * scale));
    *cr = cairo_create(s);
    cairo_scale(*cr, scale, scale);
    return s;
}

static bool pedal(const std::string& path, unsigned layers, double scale, const State& st = State())
{
    cairo_t* cr;
    cairo_surface_t* s = surface(W, H, scale, &cr);
    draw(cr, st, layers);
    cairo_destroy(cr);
    const bool ok = save(s, path);
    cairo_surface_destroy(s);
    return ok;
}

template <typename F>
static bool strip(const std::string& path, int frames, double w, double h, double scale, F fn)
{
    cairo_t* cr;
    cairo_surface_t* s = surface(w * frames, h, scale, &cr);
    for (int i = 0; i < frames; ++i) {
        cairo_save(cr);
        cairo_translate(cr, i * w + w / 2, h / 2);
        fn(cr, i);
        cairo_restore(cr);
    }
    cairo_destroy(cr);
    const bool ok = save(s, path);
    cairo_surface_destroy(s);
    return ok;
}

int main(int argc, char** argv)
{
    if (argc >= 3 && std::string(argv[1]) == "--preview") {
        const double scale = argc >= 4 ? std::atof(argv[3]) : 1.0;
        State st;
        for (int i = 4; i < argc && i - 4 < P_COUNT; ++i)
            st.value[i - 4] = static_cast<float>(std::atof(argv[i]));
        return pedal(argv[2], kLayerAll, scale, st) ? 0 : 1;
    }
    if (argc != 2) {
        std::fprintf(stderr, "usage: %s <outdir> | --preview <file.png> [scale [values...]]\n", argv[0]);
        return 1;
    }
    const std::string dir = argv[1];
    const double sc = CSS_SCALE * IMG_SCALE;
    bool ok = true;

    // static faceplate: enclosure, plate, opening, print, setup strip
    ok &= pedal(dir + "/pedal.png", kLayerBody, sc);

    ok &= strip(dir + "/knob.png", KNOB_FRAMES, BIG_BOX, BIG_BOX, sc, [](cairo_t* cr, int i) {
        knob(cr, 0, 0, BIG_R, i / double(KNOB_FRAMES - 1), false);
    });
    ok &= strip(dir + "/knob_small.png", KNOB_FRAMES, SMALL_BOX, SMALL_BOX, sc, [](cairo_t* cr, int i) {
        knob(cr, 0, 0, SMALL_R, i / double(KNOB_FRAMES - 1), false);
    });
    ok &= strip(dir + "/sel6.png", 6, SEL_BOX, SEL_BOX, sc, [](cairo_t* cr, int i) {
        knob(cr, 0, 0, SEL_R, i / 5.0, true);
    });
    ok &= strip(dir + "/model.png", 6, 110.0, 100.0, sc, [](cairo_t* cr, int i) {
        knob(cr, 0, -5.0, SEL_R, i / 5.0, true);
        text(cr, "MODEL", 0, 30.0, 8, kSoft, kCenter, true, "DejaVu Sans", 62.0, 0.0);
        text(cr, kModelNames[i], 0, 46.0, 9, kOrange, kCenter, true,
             "DejaVu Sans", 100.0, 0.0);
    });
    ok &= strip(dir + "/sel4.png", 4, SMALL_BOX, SMALL_BOX, sc, [](cairo_t* cr, int i) {
        knob(cr, 0, 0, SMALL_R, i / 3.0, true);
    });
    ok &= strip(dir + "/led.png", 2, LED_BOX, LED_BOX, sc, [](cairo_t* cr, int i) {
        led(cr, 0, 0, i == 1);
    });
    ok &= strip(dir + "/bypass.png", 2, BYPASS_W, BYPASS_H, sc, [](cairo_t* cr, int i) {
        bypass_thumb(cr, i == 0 ? -14.25 : 14.25, 0.0);
    });

    ok &= pedal(dir + "/screenshot.png", kLayerAll, CSS_SCALE);
    ok &= pedal(dir + "/thumbnail.png", kLayerAll, CSS_SCALE * 0.3);

    ok &= write_modgui_text(dir);
    if (g_fractional) {
        std::fprintf(stderr, "error: fix the layout in Artwork.hpp (positions must snap to "
                             "1.25 design units)\n");
        return 1;
    }
    return ok ? 0 : 1;
}
