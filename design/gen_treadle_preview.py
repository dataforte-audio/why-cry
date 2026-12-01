#!/usr/bin/env python3
"""Generate design/treadle-preview.svg: a three-state sheet showing the
perspective treadle at heel, mid and toe.  The same geometry drives the
modgui inline SVG / JavaScript and the cairo UI."""

import math

W, H = 780, 660
PANEL_W = 230
GAP = 30
X0 = (W - (3 * PANEL_W + 2 * GAP)) / 2

# pedal geometry in panel-local coordinates
CX = PANEL_W / 2
SHELL_TOP, SHELL_BOT = 46, 580
SHELL_HW_TOP, SHELL_HW_BOT = 84, 104
OPEN_TOP, OPEN_BOT = 76, 548
OPEN_HW_TOP, OPEN_HW_BOT = 78, 94
PAD_TOP, PAD_BOT = 96, 528
RIM = 7.0


def rr_poly(pts, r):
    """Rounded polygon path through pts (clockwise), corner radius r."""
    n = len(pts)
    d = []
    for i in range(n):
        p = pts[i]
        q = pts[(i + 1) % n]
        u = pts[(i - 1) % n]
        v1 = (p[0] - u[0], p[1] - u[1])
        v2 = (q[0] - p[0], q[1] - p[1])
        l1 = math.hypot(*v1) or 1
        l2 = math.hypot(*v2) or 1
        a = (p[0] - v1[0] / l1 * r, p[1] - v1[1] / l1 * r)
        b = (p[0] + v2[0] / l2 * r, p[1] + v2[1] / l2 * r)
        if i == 0:
            d.append("M %.2f %.2f" % a)
        else:
            d.append("L %.2f %.2f" % a)
        d.append("Q %.2f %.2f %.2f %.2f" % (p[0], p[1], b[0], b[1]))
    d.append("Z")
    return " ".join(d)


def widths(u):
    top = 60.0 + 16.0 * (u - 0.5)
    bot = 76.0 - 12.0 * (u - 0.5)
    return top, bot


def panel(xoff, u, label, sub):
    top, bot = widths(u)
    sx = xoff
    out = ['<g transform="translate(%.2f,0)">' % sx]

    # shell
    shell = [(CX - SHELL_HW_TOP, SHELL_TOP), (CX + SHELL_HW_TOP, SHELL_TOP),
             (CX + SHELL_HW_BOT, SHELL_BOT), (CX - SHELL_HW_BOT, SHELL_BOT)]
    out.append('<path d="%s" fill="url(#shell)" stroke="#05090a" stroke-width="1.4"/>'
               % rr_poly(shell, 22))
    out.append('<path d="%s" fill="none" stroke="#8fa9a7" stroke-opacity=".35" stroke-width="1"/>'
               % rr_poly([(p[0] * .985 + CX * .015, p[1] + 2) for p in shell], 20))

    # inner opening (static recess)
    opening = [(CX - OPEN_HW_TOP, OPEN_TOP), (CX + OPEN_HW_TOP, OPEN_TOP),
               (CX + OPEN_HW_BOT, OPEN_BOT), (CX - OPEN_HW_BOT, OPEN_BOT)]
    out.append('<path d="%s" fill="#05090a" stroke="#020404" stroke-width="1.2"/>'
               % rr_poly(opening, 18))

    # treadle assembly (rim + pad), driven by u
    rim = [(CX - top - RIM, PAD_TOP - 6), (CX + top + RIM, PAD_TOP - 6),
           (CX + bot + RIM, PAD_BOT + 6), (CX - bot - RIM, PAD_BOT + 6)]
    out.append('<path d="%s" fill="url(#rim)" stroke="#020404" stroke-width="1"/>'
               % rr_poly(rim, 12))

    pad = [(CX - top, PAD_TOP), (CX + top, PAD_TOP),
           (CX + bot, PAD_BOT), (CX - bot, PAD_BOT)]
    pad_d = rr_poly(pad, 10)
    out.append('<path d="%s" fill="url(#pad)" stroke="#1d2427" stroke-opacity=".55" stroke-width=".8"/>'
               % pad_d)

    # ribs: vertical lines in local x = -1..1, clipped to the pad
    out.append('<clipPath id="clip%d"><path d="%s"/></clipPath>' % (int(xoff), pad_d))
    out.append('<g clip-path="url(#clip%d)">' % int(xoff))
    # shadow toward the raised end: darken the far end of the pad
    out.append('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="url(#tilt%d)"/>'
               % (CX - max(top, bot) - 10, PAD_TOP - 8, 2 * max(top, bot) + 20,
                  PAD_BOT - PAD_TOP + 16, 0 if u < 0.5 else 1))
    nrib = 19
    for i in range(nrib):
        x = -1.0 + 2.0 * i / (nrib - 1)
        x1 = CX + x * top
        x2 = CX + x * bot
        out.append('<line x1="%.2f" y1="%.1f" x2="%.2f" y2="%.1f" '
                   'stroke="#040607" stroke-width="2.0"/>' % (x1, PAD_TOP - 2, x2, PAD_BOT + 2))
        out.append('<line x1="%.2f" y1="%.1f" x2="%.2f" y2="%.1f" '
                   'stroke="#2a3134" stroke-opacity=".55" stroke-width=".7"/>'
                   % (x1 + 1.4, PAD_TOP - 2, x2 + 1.4, PAD_BOT + 2))
    out.append('</g>')

    # a small printed wordmark near the heel, scaled to the local width
    # (no shear: a vector redraw would project the outline properly)
    wy = PAD_BOT - 26
    wl = top + (bot - top) * (wy - PAD_TOP) / (PAD_BOT - PAD_TOP)
    out.append('<text x="%.1f" y="%.1f" text-anchor="middle" font-family="DejaVu Sans Condensed" '
               'font-weight="bold" font-size="%.1f" fill="#d9d2bf" fill-opacity=".80" '
               'letter-spacing=".6">WHY CRY?</text>'
               % (CX, wy, max(6.0, wl * 0.20)))

    # screws
    for (sx_, sy_) in ((CX - 62, 64), (CX + 62, 64), (CX - 80, 562), (CX + 80, 562)):
        out.append('<circle cx="%.1f" cy="%.1f" r="4.2" fill="url(#screw)" stroke="#040606" stroke-width=".6"/>'
                   % (sx_, sy_))
        out.append('<path d="M %.1f %.1f L %.1f %.1f M %.1f %.1f L %.1f %.1f" stroke="#0a0d0e" '
                   'stroke-width="1.1" stroke-linecap="round"/>'
                   % (sx_ - 2.4, sy_ - 0.6, sx_ + 2.4, sy_ + 0.6,
                      sx_ - 0.6, sy_ + 2.4, sx_ + 0.6, sy_ - 2.4))

    out.append('<text x="%.1f" y="%.1f" text-anchor="middle" font-family="DejaVu Sans Condensed" '
               'font-weight="bold" font-size="12" fill="#e6e0d0">%s</text>'
               % (CX, 624, label))
    out.append('<text x="%.1f" y="%.1f" text-anchor="middle" font-family="DejaVu Sans" '
               'font-size="9" fill="#d9782f">%s</text>' % (CX, 640, sub))
    out.append('</g>')
    return "\n".join(out)


def main():
    panels = []
    for i, (u, label, sub) in enumerate((
            (0.0, "HEEL", "u = 0   pressed heel is the wide end"),
            (0.5, "MID", "u = 0.5   flat treadle"),
            (1.0, "TOE", "u = 1   pressed toe is the wide end"))):
        panels.append(panel(X0 + i * (PANEL_W + GAP), u, label, sub))

    svg = """<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">
<defs>
  <linearGradient id="shell" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0" stop-color="#27474a"/>
    <stop offset=".55" stop-color="#163033"/>
    <stop offset="1" stop-color="#0b1b1d"/>
  </linearGradient>
  <linearGradient id="rim" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0" stop-color="#b9c0bb"/>
    <stop offset=".18" stop-color="#5a6663"/>
    <stop offset=".75" stop-color="#232b2b"/>
    <stop offset="1" stop-color="#0b1011"/>
  </linearGradient>
  <linearGradient id="pad" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0" stop-color="#12181a"/>
    <stop offset=".5" stop-color="#0a0e0f"/>
    <stop offset="1" stop-color="#06090a"/>
  </linearGradient>
  <linearGradient id="tilt0" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0" stop-color="#000" stop-opacity=".55"/>
    <stop offset=".55" stop-color="#000" stop-opacity=".05"/>
    <stop offset="1" stop-color="#fff" stop-opacity=".05"/>
  </linearGradient>
  <linearGradient id="tilt1" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0" stop-color="#fff" stop-opacity=".06"/>
    <stop offset=".45" stop-color="#000" stop-opacity=".05"/>
    <stop offset="1" stop-color="#000" stop-opacity=".55"/>
  </linearGradient>
  <radialGradient id="screw" cx=".35" cy=".3" r=".75">
    <stop offset="0" stop-color="#c7ccc8"/>
    <stop offset="1" stop-color="#3a4341"/>
  </radialGradient>
  <radialGradient id="bg" cx=".5" cy=".35" r=".9">
    <stop offset="0" stop-color="#203b3e"/>
    <stop offset="1" stop-color="#0a1517"/>
  </radialGradient>
</defs>
<rect width="%d" height="%d" fill="url(#bg)"/>
<text x="24" y="22" font-family="DejaVu Sans Condensed" font-weight="bold" font-size="18"
      fill="#e6e0d0">Why Cry? — treadle perspective</text>
<text x="24" y="38" font-family="DejaVu Sans" font-size="10" fill="#8fb0ac">
  exaggerated keystone: the pressed end is the near/wide end; the raised end recedes and narrows
</text>
%s
</svg>
""" % (W, H, W, H, W, H, "\n".join(panels))
    with open("design/treadle-preview.svg", "w") as f:
        f.write(svg)
    print("wrote design/treadle-preview.svg")


if __name__ == "__main__":
    main()
