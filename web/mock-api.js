/* Demo: beantwortet die Anfragen der Einstellungsseite im Browser (statt src/web.cpp).
   Die Uhr selbst ist echt, sie läuft als WebAssembly (web/clock-view.js). */
window.DEMO = true;
(function () {
  var real = window.fetch, t0 = Date.now(), nets = ['FRITZ!Box Demo'], appass = 0, password = 0, scanAt = 0, host = 'retro-clock', ntp = 'de.pool.ntp.org';
  var found = [['FRITZ!Box Demo', -52, 0], ['Werkstatt', -64, 0], ['Wohnzimmer', -71, 0], ['Gast', -83, 1]];
  var log = [], src = 2, syncAt = Date.now();
  var view = window.view = new ClockView(document.getElementById('lcd'));
  function note(t) {
    var d = new Date(), z = function (n) { return String(n).padStart(2, '0'); };
    log.push(z(d.getDate()) + '.' + z(d.getMonth() + 1) + '. ' + d.toTimeString().slice(0, 8) + '  ' + t);
    log = log.slice(-40);
  }
  note('Retro-Uhr Demo'); note('Verbinde mit "FRITZ!Box Demo"'); note('Verbunden: http://retro-clock-1.local, http://192.168.178.42'); note('Uhrzeit aus dem Internet erhalten');
  view.ready.catch(function () {
    document.querySelector('.cap').textContent = 'WebAssembly?';
  });
  // Zeitsprung für die Demo, Text in beiden Sprachen
  var b = document.getElementById('jumpBtn');
  window.demoText = function () {
    var en = document.documentElement.lang === 'en';
    view.ready.then(function () { view.set('lang', en ? 1 : 0); });   // Display in der Sprache der Seite
    b.textContent = view.shifted() ? (en ? 'Back to the real time' : 'Zurück zur echten Uhrzeit') : (en ? 'Jump to just before the full hour' : 'Kurz vor die volle Stunde springen');
  };
  b.addEventListener('click', function () { if (view.shifted()) { view.real(); } else { view.jump(); } window.demoText(); });

  function config(bad) { return { p: view.params(), host: host, ntp: ntp, bad: bad || '', zones: view.zones() }; }
  function stamp() { var d = view.now(), z = function (n) { return String(n).padStart(2, '0'); }; return d.getFullYear() + '-' + z(d.getMonth() + 1) + '-' + z(d.getDate()) + ' ' + d.toTimeString().slice(0, 8); }
  function answer(path, d) {
    var p = view.params(), k;
    if (path === '/api/config') {
      for (k in p) { if (d.has(k)) { view.set(k, +d.get(k)); } }
      if (d.has('tz')) { view.zone(view.zones()[+d.get('tz')]); }
      if (d.has('host')) { if (!/^[a-z0-9]([a-z0-9-]{0,30}[a-z0-9])?$/i.test(d.get('host'))) { return config('host'); } host = d.get('host').toLowerCase(); note('Name im Netz: ' + host + '.local'); }
      if (d.has('ntp')) { if (!/^[a-z0-9.:-]+$/i.test(d.get('ntp'))) { return config('ntp'); } ntp = d.get('ntp'); }
      return config();
    }
    if (path === '/api/defaults') { for (k in p) { if (k !== 'lang') { view.set(k, p[k][3]); } } view.zone(''); note('Einstellungen auf Standard zurückgesetzt'); return config(); }
    if (path === '/api/press') { view.press(d.get('key'), d.get('long') === '1'); return config(); }
    if (path === '/api/timer') { view.timer(+d.get('start') || 0); return { r: 'ok' }; }
    if (path === '/api/ringoff') { view.ringOff(); return { r: 'ok' }; }
    if (path === '/api/password') {
      var pw = d.get('pw');
      if (pw && pw.length < 4) { return { r: 'short' }; }
      password = pw ? 1 : 0;
      return { r: 'ok', token: '' };
    }
    if (path === '/api/time') { if (d.get('force')) { src = 1; view.real(); window.demoText(); note('Uhrzeit vom Browser übernommen'); } return { r: 'ok' }; }
    if (path === '/api/reset' || path === '/api/restart') { t0 = Date.now(); note('Retro-Uhr Demo'); return { r: 'ok' }; }
    if (path === '/api/status') {
      var on = nets.length > 0;
      return { base: host, host: host + '-1', boards: [], online: +on, ssid: nets[0] || '', ip: on ? '192.168.178.42' : '', rssi: on ? -52 : 0, ap: +!on, appass: appass, fps: view.fps || 0,
               heap: 96, psram: 7900, up: Math.round((Date.now() - t0) / 1000), night: 0, ring: view.ring(), snooze: view.snooze(), timer: view.timerLeft(), pw: password, src: src, sync: src === 2 ? Math.round((Date.now() - syncAt) / 1000) : -1,
               v: 'Demo', time: stamp(), nets: nets };
    }
    if (path === '/api/scan') { scanAt = Date.now(); return { running: 1 }; }
    if (path === '/api/scan?poll') {
      return Date.now() - scanAt < 1500 ? { running: 1 } : { running: 0, networks: found.map(function (f) { return { ssid: f[0], rssi: f[1], open: f[2] }; }) };
    }
    if (path === '/api/wifi') {
      var s = d.get('ssid');
      if (nets.indexOf(s) < 0) { if (nets.length >= 8) { return { r: 'full' }; } nets.push(s); }
      return { r: 'ok' };
    }
    if (path === '/api/wifi/delete') { nets = nets.filter(function (n) { return n !== d.get('ssid'); }); return { r: 'ok' }; }
    if (path === '/api/appass') { appass = d.get('pw') ? 1 : 0; return { r: 'ok' }; }
    return { r: 'notfound' };
  }
  window.fetch = function (url, opt) {
    if (String(url).indexOf('/api/') !== 0) { return real.apply(this, arguments); }
    return view.ready.then(function () {
      if (url === '/api/log') { return new Response(log.join('\n') + '\n'); }
      return new Response(JSON.stringify(answer(url, (opt && opt.body) || new URLSearchParams())), { headers: { 'Content-Type': 'application/json' } });
    });
  };
})();
