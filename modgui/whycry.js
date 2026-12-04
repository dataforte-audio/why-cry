(function(event, funcs) {
  var root = event && event.icon ? (event.icon[0] || event.icon) : null;
  if (!root || !root.querySelector) return;
  var svg = root.querySelector('.wc-treadle');
  if (!svg) return;
  var rim = svg.querySelector('.wc-rim'), pad = svg.querySelector('.wc-pad');
  var shade = svg.querySelector('.wc-shade');
  var clip = svg.querySelector('.wc-pad-clip');
  var ribs = svg.querySelectorAll('.wc-rib');
  var his = svg.querySelectorAll('.wc-rib-hi');
  var CX=160, PAD_TOP=32, PAD_BOT=496;
  var RIM_W=8, RIM_Y=6, PAD_CORNER=10, RIM_CORNER=12;
  var T0=88, TK=26, B0=128, BK=20;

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
    if (clip) clip.setAttribute('d', pd);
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
})