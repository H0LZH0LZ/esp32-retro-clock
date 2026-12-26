/* Laufende Anzeige im Browser: src/clock aus der Firmware als WebAssembly (CLOCK_WASM).
   Benutzt von Projektseite und Demo.
     const v = new ClockView(canvas); await v.ready; v.set('style', 1); v.press('boot', false);   */
window.ClockView = function (cv) {
  var self = this, ctx = cv.getContext('2d'), ex = null, idx = {}, W = 320, H = 170, shift = 0;
  cv.width = W; cv.height = H;
  self.onChange = null;                      // (Schlüssel, Wert) nach einem Tastendruck
  function str(p) {
    var u = new Uint8Array(ex.memory.buffer), e = p;
    while (u[e]) { e++; }
    return new TextDecoder().decode(u.slice(p, e));
  }
  function tick() {
    var d = self.now();
    ex.time(d.getFullYear(), d.getMonth() + 1, d.getDate(), (d.getDay() + 6) % 7, d.getHours(), d.getMinutes(), d.getSeconds(), d.getMilliseconds());
  }
  self.now = function () { return new Date(Date.now() + shift + zoneShift); };
  var zoneShift = 0;
  // Andere Zeitzone als die des Besuchers: Differenz in ms, '' = Ortszeit
  self.zone = function (name) {
    zoneShift = 0;
    if (!name) { return; }
    try {
      var n = new Date(), wall = function (o) { return new Date(n.toLocaleString('en-US', o)).getTime(); };
      zoneShift = wall({ timeZone: name }) - wall({});
    } catch (e) {}
  };
  // Kurz vor die nächste volle Stunde springen bzw. zurück zur echten Uhrzeit
  self.jump = function () {
    var d = self.now(), t = new Date(d);
    t.setMinutes(59, 56, 0);
    if (t <= d) { t = new Date(t.getTime() + 3600000); }
    shift += t - d;
  };
  self.real = function () { shift = 0; };
  self.shifted = function () { return shift !== 0; };
  self.set = function (key, v) { if (ex && key in idx) { ex.set(idx[key], v); if (key === 'rot') { cv.style.transform = +v ? 'rotate(180deg)' : ''; } } };
  self.get = function (key) { return ex.get(idx[key]); };
  self.params = function () {                // {Schlüssel: [Wert, kleinster, größter, Standard]} wie /api/config
    var o = {};
    for (var k in idx) { o[k] = [ex.get(idx[k]), ex.limit(idx[k], 0), ex.limit(idx[k], 1), ex.limit(idx[k], 2)]; }
    return o;
  };
  self.zones = function () { var a = []; for (var i = 0; i < ex.zones(); i++) { a.push(str(ex.zone(i))); } return a; };
  self.press = function (key, long) {
    if (!ex) { return; }
    var p = ex.press(key === 'key' ? 1 : 0, long ? 1 : 0, performance.now());
    if (p >= 0 && self.onChange) { self.onChange(Object.keys(idx)[p], ex.get(p)); }
  };
  self.timer = function (minutes) { ex.timer(minutes, performance.now()); };
  self.timerLeft = function () { return ex.timerLeft(performance.now()); };
  self.ring = function () { return ex.ring(); };
  self.ringOff = function () { ex.ringoff(); };
  self.snooze = function () { return ex.snooze(); };
  self.ready = Promise.resolve().then(function () {
    // snprintf bringt Verweise auf Dateifunktionen mit, die nie aufgerufen werden
    var none = function () { return 0; };
    return WebAssembly.instantiate(Uint8Array.from(atob(window.CLOCK_WASM), function (c) { return c.charCodeAt(0); }),
      { wasi_snapshot_preview1: { fd_close: none, fd_seek: none, fd_write: none } });
  }).then(function (r) {
    ex = r.instance.exports;
    if (ex._initialize) { ex._initialize(); }
    for (var i = 0; i < ex.params(); i++) { idx[str(ex.key(i))] = i; }
    var visible = true;
    if (window.IntersectionObserver) {
      new IntersectionObserver(function (e) { visible = e[e.length - 1].isIntersecting; }).observe(cv);
    }
    requestAnimationFrame(function loop() {
      requestAnimationFrame(loop);
      if (!visible) { return; }
      tick();
      var p = ex.frame(performance.now());
      if (p) { ctx.putImageData(new ImageData(new Uint8ClampedArray(ex.memory.buffer, p, W * H * 4), W, H), 0, 0); }
      // Beleuchtung nachahmen, aber so, dass auch die dunkelste Stufe erkennbar bleibt
      var level = ex.backlight(), b = level < 0.5 ? 0.04 : 0.25 + 0.75 * Math.sqrt(level / 100);
      if (b !== self.light) { self.light = b; cv.style.filter = b > 0.99 ? '' : 'brightness(' + b.toFixed(3) + ')'; }
    });
    return self;
  });
};
