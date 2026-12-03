// The LED MATRIX's own pages (apps.html, fire.html, music.html: made by tools/hf-matrixpages.py from the sketch)
// inside Home Front. At home the matrix serves them itself (http://matrix3d.local); here they sit in a frame of
// error.blue/thuisfront (#mx.fire=HF-XXXXXX), and their requests (/fs, /fx?poke=1, ...) go to the matrix through
// Home Front's connection: this page -> the frame's parent (postMessage {mx:"req", r, p}) -> error.blue ->
// the matrix, and back ({mx:"res", r, s, j}). Loaded first, before the page's own script.
(function () {
  'use strict';
  if (window.parent === window) { location.replace('/thuisfront/'); return; }    // only inside Home Front
  var O = location.origin, wait = {}, polls = {}, n = Math.floor(Math.random() * 1e6) * 1000;

  addEventListener('message', function (e) {
    var m = e.data;
    // what the LOG-CUBE just did (Home Front tells): the page's BLOW indicator listens for 'mxcube'
    if (e.origin === O && e.source === window.parent && m && m.mx === 'cube') {
      window.dispatchEvent(new CustomEvent('mxcube', { detail: m }));
      return;
    }
    if (e.origin !== O || e.source !== window.parent || !m || m.mx !== 'res') return;
    var w = wait[m.r];
    if (!w) return;
    delete wait[m.r];
    clearTimeout(w.t);
    w.done(m);
  });

  function ask(p) {
    return new Promise(function (ok, no) {
      var r = ++n;
      wait[r] = {
        done: function (m) {
          if (m.s === 204) return ok(new Response(null, { status: 204 }));
          if (m.s >= 200 && m.s < 300) return ok(new Response(JSON.stringify(m.j), { status: 200, headers: { 'Content-Type': 'application/json' } }));
          no(new Error('matrix: ' + m.s));
        },
        t: setTimeout(function () { delete wait[r]; no(new Error('matrix: no answer')); }, 9000),
      };
      window.parent.postMessage({ mx: 'req', r: r, p: p }, O);
    });
  }

  var real = window.fetch.bind(window);
  window.fetch = function (u, o) {
    var p = String(u && u.url ? u.url : u);
    if (/^https?:/.test(p)) { var l = new URL(p); p = l.origin === O ? l.pathname + l.search : p; }
    if (!/^\/[a-z]{1,6}(\?|$)/.test(p)) return real(u, o);
    if (p.indexOf('?') >= 0) return ask(p);    // something to do: every one goes
    // a poll (the state, the LEDs' picture): one on its way at a time, the others share its answer
    if (!polls[p]) {
      var q = ask(p);
      polls[p] = q;
      q.then(function () { delete polls[p]; }, function () { delete polls[p]; });
    }
    return polls[p].then(function (r) { return r.clone(); });
  };

  // ← HOME FRONT: back to the screens
  document.addEventListener('click', function (e) {
    var a = e.target && e.target.closest ? e.target.closest('a[data-mx]') : null;
    if (!a) return;
    e.preventDefault();
    window.parent.postMessage({ mx: a.getAttribute('data-mx') }, O);
  }, true);
})();
