#!/usr/bin/env python3
"""
Functional check for the modgui treadle JavaScript.

Loads modgui/icon.html + modgui/whycry.js in headless Chrome, calls the
modgui:javascript callback with a `start` event and then `change` events
for WAH = 0 and 10, and checks that:
  * the pad, rim and shade paths change;
  * the top half-width grows with WAH and the bottom half-width shrinks
    (the pressed end is the wide end).

The callback is called exactly as mod-ui does it (event.icon is a
jQuery-like wrapper, event.ports carries the initial values, and the
second argument is the jsFuncs object), without needing a running mod-ui.

usage: modgui_js_check.py <modgui-dir> <out-dir>
"""

import json
import os
import re
import subprocess
import sys


def main():
    if len(sys.argv) != 3:
        sys.exit("usage: modgui_js_check.py <modgui-dir> <out-dir>")
    mg, out = sys.argv[1], sys.argv[2]

    html = open(os.path.join(mg, "icon.html")).read()
    css = open(os.path.join(mg, "stylesheet.css")).read()
    js = open(os.path.join(mg, "whycry.js")).read()

    html = re.sub(r"\{\{#.*?\}\}.*?\{\{/.*?\}\}", "", html, flags=re.S)
    html = html.replace("{{{ns}}}", "")
    css = css.replace("{{{ns}}}", "").replace("/resources/", "")

    script = """
<script>
var fn = %s;
var root = document.querySelector('.mod-pedal');
var svg = root.querySelector('.wc-treadle');
var pad = root.querySelector('.wc-pad');
var rim = root.querySelector('.wc-rim');
var shade = root.querySelector('.wc-shade');
var clip = root.querySelector('.wc-pad-clip');
if (!svg || !pad || !rim || !shade || !clip) {
  document.title = 'FAIL no-svg';
} else {
  function call(type, symbol, value) {
    fn({type: type, symbol: symbol, value: value, icon: [root],
        ports: [{symbol: 'wah', value: 5}]},
       {set_port_value: function () {}});
  }
  call('start');
  var d5 = pad.getAttribute('d'), r5 = rim.getAttribute('d'), s5 = shade.getAttribute('d');
  var c5 = clip.getAttribute('d');
  var t5 = parseFloat(svg.getAttribute('data-top')), b5 = parseFloat(svg.getAttribute('data-bot'));
  call('change', 'wah', 0);
  var d0 = pad.getAttribute('d'), r0 = rim.getAttribute('d'), s0 = shade.getAttribute('d');
  var c0 = clip.getAttribute('d');
  var t0 = parseFloat(svg.getAttribute('data-top')), b0 = parseFloat(svg.getAttribute('data-bot'));
  call('change', 'wah', 10);
  var d10 = pad.getAttribute('d'), r10 = rim.getAttribute('d'), s10 = shade.getAttribute('d');
  var c10 = clip.getAttribute('d');
  var t10 = parseFloat(svg.getAttribute('data-top')), b10 = parseFloat(svg.getAttribute('data-bot'));
  var ok = (t0 < t5 && t5 < t10) && (b0 > b5 && b5 > b10) &&
           d0 !== d5 && d10 !== d5 && r0 !== r5 && r10 !== r5 &&
           s0 !== s5 && s10 !== s5 && c0 !== c5 && c10 !== c5;
  document.title = ok ? 'PASS' :
    ('FAIL ' + [t0, t5, t10, b0, b5, b10].join('|') + ' ' +
     [d0 !== d5, d10 !== d5, r0 !== r5, r10 !== r5, s0 !== s5, s10 !== s5,
      c0 !== c5, c10 !== c5].join(''));
}
</script>
""" % js

    page = os.path.abspath(os.path.join(out, "_jscheck.html"))
    with open(page, "w") as f:
        f.write("<!DOCTYPE html><html><head><style>%s</style></head><body>%s%s</body></html>"
                % (css, html, script))
    try:
        got = subprocess.run(
            ["google-chrome", "--headless", "--disable-gpu", "--no-sandbox",
             "--virtual-time-budget=3000", "--dump-dom", "file://" + page],
            check=True, capture_output=True, timeout=60)
    finally:
        os.remove(page)

    dom = got.stdout.decode("utf-8", "replace")
    m = re.search(r"<title>(.*?)</title>", dom, re.S)
    title = m.group(1).strip() if m else "(no title)"
    print("treadle JS: %s" % title)
    if title == "PASS":
        print("PASS: treadle JS updates the SVG and reverses the taper")
        return 0
    print("FAIL: treadle JS did not behave as expected")
    return 1


if __name__ == "__main__":
    sys.exit(main())
