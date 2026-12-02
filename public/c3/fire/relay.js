// error.blue/c3/fire/: the CAMPFIRE board's own page (esp32/C3Fire/fire_page.h, copied here by tools/c3-firepage.py),
// served over https so the phone's microphone works. The board's page sends you here with ?id=HF-C3XXXX&home=CODE.
// The page's requests (/fs, /fx?blow=1..., /mf) go to the board through error.blue's Home Front relay:
//   this page -> wss://error.blue/api/hf/ws?id=&home=  {t:"req", r, p} -> the board -> {t:"res", r, s, j}
// Loaded first, before the page's own script.
(function () {
  'use strict';
  var q = new URLSearchParams(location.search), store = function (k, v) { try { if (v === undefined) return localStorage.getItem(k); localStorage.setItem(k, v); } catch (e) {} };
  var id = String(q.get('id') || store('c3fire.id') || '').toUpperCase(), home = String(q.get('home') || store('c3fire.home') || '').toUpperCase();
  if (q.get('id')) { store('c3fire.id', id); store('c3fire.home', home); history.replaceState(null, '', location.pathname); }
  var bar = null, barMsg = '', ws = null, wait = {}, n = 0, polls = {}, lastFrame = null, lastFrameAt = 0, fails = 0;

  function say(msg) {                                    // a line at the top while it isn't working
    barMsg = msg;
    if (!bar && document.body) {
      bar = document.createElement('div');
      bar.style.cssText = 'position:fixed;top:0;left:0;right:0;z-index:99;padding:8px 12px;background:#5a1d06;color:#ffd27a;font:13px ui-monospace,monospace;text-align:center';
      document.body.appendChild(bar);
    }
    if (bar) { bar.textContent = msg; bar.style.display = msg ? '' : 'none'; }
  }
  document.addEventListener('DOMContentLoaded', function () { say(barMsg); });
  if (!/^HF-[A-F0-9]{4,12}$/.test(id)) { barMsg = 'Open this page with the button on the board\'s own page (BLOW INTO THE MICROPHONE).'; return; }

  function connect() {
    say('CONNECTING TO THE CAMPFIRE...');
    ws = new WebSocket('wss://' + location.host + '/api/hf/ws?id=' + encodeURIComponent(id) + '&home=' + encodeURIComponent(home));
    ws.onmessage = function (e) {
      if (typeof e.data !== 'string') return;
      var m;
      try { m = JSON.parse(e.data); } catch (x) { return; }
      if (m.t !== 'res' || !wait[m.r]) return;
      var w = wait[m.r];
      delete wait[m.r];
      clearTimeout(w.t);
      w.done(m);
    };
    ws.onclose = function () {
      for (var r in wait) { clearTimeout(wait[r].t); wait[r].no(new Error('closed')); }
      wait = {};
      say('THE CONNECTION DROPPED: TRYING AGAIN...');
      setTimeout(connect, 2500);
    };
  }
  connect();

  function ask(p) {
    return new Promise(function (ok, no) {
      if (!ws || ws.readyState !== 1) return no(new Error('not connected'));
      var r = ++n;
      wait[r] = {
        no: no,
        done: function (m) {
          if (m.s >= 200 && m.s < 300) { fails = 0; say(''); return ok(new Response(JSON.stringify(m.j), { status: 200, headers: { 'Content-Type': 'application/json' } })); }
          if (m.s === 503 && ++fails > 2) say('THE CAMPFIRE IS NOT ONLINE: is the board on and on WiFi?');
          no(new Error('campfire: ' + m.s));
        },
        t: setTimeout(function () { delete wait[r]; if (++fails > 2) say('THE CAMPFIRE DOES NOT ANSWER...'); no(new Error('no answer')); }, 9000),
      };
      ws.send(JSON.stringify({ t: 'req', r: r, p: p }));
    });
  }

  var real = window.fetch.bind(window);
  window.fetch = function (u, o) {
    var p = String(u && u.url ? u.url : u);
    if (/^https?:/.test(p)) { var l = new URL(p); if (l.origin !== location.origin) return real(u, o); p = l.pathname + l.search; }
    if (!/^\/[a-z]{1,6}(\?|$)/.test(p)) return real(u, o);
    if (p.indexOf('?') >= 0) return ask(p);              // something to do: every one goes
    if (p === '/mf' && lastFrame && Date.now() - lastFrameAt < 240) return Promise.resolve(lastFrame.clone());   // the picture: 4 a second is plenty
    if (!polls[p]) {                                     // a poll: one on its way at a time, the others share its answer
      var pr = ask(p);
      polls[p] = pr;
      pr.then(function (r) { delete polls[p]; if (p === '/mf') { lastFrame = r.clone(); lastFrameAt = Date.now(); } }, function () { delete polls[p]; });
    }
    return polls[p].then(function (r) { return r.clone(); });
  };
})();
