/*
 * Why Cry? - scalable cairo UI (DPF).
 *
 * The pedal is drawn by Artwork.hpp in a fixed design space and scaled to
 * the window, keeping the aspect ratio.  Interaction is mapped through the
 * artwork's control table:
 *   treadle   drag left/right (Shift: fine), mouse wheel
 *   knobs     drag up/down (Shift: fine), mouse wheel, double-click reset
 *   selectors click to advance, wheel steps
 *   bypass    click toggles
 *
 * Copyright (C) 2026 Dataforte
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "DistrhoUI.hpp"
#include "Artwork.hpp"
#include "Presets.hpp"

#include <algorithm>

START_NAMESPACE_DISTRHO

using DGL_NAMESPACE::CairoGraphicsContext;

static_assert(static_cast<int>(wc_art::P_COUNT) == static_cast<int>(kParamCount), "artwork and plugin parameter lists differ");

class UIWhyCry : public UI
{
public:
    UIWhyCry()
        : UI(DISTRHO_UI_DEFAULT_WIDTH, DISTRHO_UI_DEFAULT_HEIGHT)
    {
        const double s = getScaleFactor();
        if (s != 1.0)
            setSize(static_cast<uint>(wc_art::W * s), static_cast<uint>(wc_art::H * s));
        // resizable from half to any size, aspect ratio kept
        setGeometryConstraints(static_cast<uint>(wc_art::W * 0.5 * s),
                               static_cast<uint>(wc_art::H * 0.5 * s), true, false);

        for (int i = 0; i < wc_art::P_COUNT; ++i)
            fDefaults[i] = fState.value[i];
    }

protected:
    // ---- host -> UI ------------------------------------------------
    void parameterChanged(const uint32_t index, const float value) override
    {
        if (index < static_cast<uint32_t>(wc_art::P_COUNT)) {
            fState.value[index] = value;
            repaint();
        }
    }

    // LV2 UI programs extension (and the equivalent VST3/CLAP callbacks):
    // the host has already loaded the program on the plugin side, so mirror
    // the values in the face without writing them back.
    void programLoaded(const uint32_t index) override
    {
        if (index >= preset_data::kCount)
            return;
        for (uint32_t i = 0; i < static_cast<uint32_t>(wc_art::P_COUNT); ++i)
            fState.value[i] = preset_data::kEntries[index].value[i];
        repaint();
    }

    // ---- drawing ---------------------------------------------------
    void onCairoDisplay(const CairoGraphicsContext& context) override
    {
        cairo_t* const cr = context.handle;
        updateTransform();

        cairo_set_source_rgb(cr, 0.05, 0.06, 0.06);
        cairo_paint(cr);

        cairo_save(cr);
        cairo_translate(cr, fOffX, fOffY);
        cairo_scale(cr, fScale, fScale);
        wc_art::draw(cr, fState);
        cairo_restore(cr);
    }

    // ---- interaction -----------------------------------------------
    bool onMouse(const MouseEvent& ev) override
    {
        if (ev.button != 1)
            return false;

        if (!ev.press) {
            if (fDragging >= 0) {
                editParameter(fDragging, false);
                fDragging = -1;
                return true;
            }
            return false;
        }

        const wc_art::Control* c = hit(ev.pos.getX(), ev.pos.getY());
        if (c == nullptr)
            return false;

        if (c->kind == wc_art::kKnob || c->kind == wc_art::kTreadle) {
            const bool dbl = c->param == fLastClickParam && ev.time - fLastClickTime < 350;
            fLastClickParam = c->param;
            fLastClickTime = ev.time;
            if (dbl) {
                setValue(c->param, fDefaults[c->param], true);
                return true;
            }
            fDragging = c->param;
            fDragX = ev.pos.getX();
            fDragY = ev.pos.getY();
            fDragValue = fState.value[c->param];
            editParameter(c->param, true);
            return true;
        }

        if (c->kind == wc_art::kSelector) {
            // advance to the next position, wrapping
            int v = static_cast<int>(std::lround(fState.value[c->param])) + 1;
            if (v > c->positions - 1)
                v = 0;
            setValue(c->param, static_cast<float>(v), true);
            return true;
        }

        // bypass
        setValue(c->param, fState.value[c->param] > 0.5f ? 0.0f : 1.0f, true);
        return true;
    }

    bool onMotion(const MotionEvent& ev) override
    {
        if (fDragging < 0)
            return false;
        const wc_art::Control* c = control(fDragging);
        const double span = c->max - c->min;
        double pixelsPerTravel = 200.0 * fScale;
        if (ev.mod & kModifierShift)
            pixelsPerTravel *= 10.0;
        // the treadle is a vertical rocker: up = toe, down = heel
        const double d = fDragY - ev.pos.getY();
        const double dv = d / pixelsPerTravel * span;
        setValue(fDragging, static_cast<float>(fDragValue + dv), false);
        return true;
    }

    bool onScroll(const ScrollEvent& ev) override
    {
        const wc_art::Control* c = hit(ev.pos.getX(), ev.pos.getY());
        if (c == nullptr)
            return false;
        if (c->kind == wc_art::kSelector) {
            int v = static_cast<int>(std::lround(fState.value[c->param])) +
                    (ev.delta.getY() > 0 ? 1 : -1);
            if (v < 0)
                v = c->positions - 1;
            if (v > c->positions - 1)
                v = 0;
            setValue(c->param, static_cast<float>(v), true);
            return true;
        }
        if (c->kind == wc_art::kKnob || c->kind == wc_art::kTreadle) {
            const double step = (c->max - c->min) / ((ev.mod & kModifierShift) ? 500.0 : 50.0);
            setValue(c->param, static_cast<float>(fState.value[c->param] + ev.delta.getY() * step), true);
            return true;
        }
        return false;
    }

private:
    wc_art::State fState;
    float fDefaults[wc_art::P_COUNT];
    double fScale = 1.0, fOffX = 0.0, fOffY = 0.0;
    int fDragging = -1;
    double fDragX = 0.0, fDragY = 0.0;
    double fDragValue = 0.0;
    int fLastClickParam = -1;
    uint fLastClickTime = 0;

    void updateTransform()
    {
        const double w = getWidth(), h = getHeight();
        fScale = std::min(w / wc_art::W, h / wc_art::H);
        fOffX = (w - wc_art::W * fScale) / 2.0;
        fOffY = (h - wc_art::H * fScale) / 2.0;
    }

    static const wc_art::Control* control(const int param)
    {
        for (const wc_art::Control& c : wc_art::kControls)
            if (c.param == param)
                return &c;
        return nullptr;
    }

    const wc_art::Control* hit(const double px, const double py)
    {
        updateTransform();
        const double x = (px - fOffX) / fScale;
        const double y = (py - fOffY) / fScale;
        for (const wc_art::Control& c : wc_art::kControls) {
            if (c.kind == wc_art::kToggle || c.kind == wc_art::kTreadle) {
                if (std::abs(x - c.x) <= c.w / 2 && std::abs(y - c.y) <= c.h / 2)
                    return &c;
            } else {
                const double dx = x - c.x, dy = y - c.y;
                if (dx * dx + dy * dy <= c.r * c.r)
                    return &c;
            }
        }
        return nullptr;
    }

    // set locally, notify the host (wrapping in a gesture when needed)
    void setValue(const int param, float value, const bool gesture)
    {
        const wc_art::Control* c = control(param);
        value = std::max(static_cast<float>(c->min), std::min(static_cast<float>(c->max), value));
        if (c->kind == wc_art::kSelector)
            value = static_cast<float>(std::lround(value));
        else if (c->kind == wc_art::kToggle)
            value = value > 0.5f ? 1.0f : 0.0f;

        if (gesture)
            editParameter(param, true);
        fState.value[param] = value;
        setParameterValue(param, value);
        if (gesture)
            editParameter(param, false);
        repaint();
    }

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UIWhyCry)
};

UI* createUI()
{
    return new UIWhyCry();
}

END_NAMESPACE_DISTRHO
