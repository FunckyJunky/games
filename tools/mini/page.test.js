// The flasher page with a pretend board on a pretend cable: npx wrangler dev --port 8799 --local, then node tools/mini/page.test.js [folder for pictures]
const { chromium } = require('playwright'); const U = 'http://localhost:8799', out = process.argv[2]; let bad = 0;
const ok = (n, v) => { console.log((v ? 'ok      ' : 'FAILED  ') + n); if (!v) bad++; };
(async () => {
  const key = [...Array(32)].map(() => '0123456789abcdef'[Math.random() * 16 | 0]).join('');
  const b = await chromium.launch(), ctx = await b.newContext({ viewport: { width: 1000, height: 1500 } }), p = await ctx.newPage();
  p.on('pageerror', (e) => { console.log('PAGE ERROR', e.message); bad++; }); await ctx.route('**fonts.g**', (r) => r.abort());
  const board = { app: 'mouse', v: '1.0', done: 0, err: '' };
  const next = async () => { const r = await fetch(`${U}/api/mini/next?app=${board.app}&v=${board.v}&id=AB12&rssi=-50&done=${board.done}${board.err ? '&err=' + board.err : ''}`, { headers: { 'x-mini-key': key } }); return { status: r.status, ...(await r.json()) }; };
  await p.exposeFunction('boardOnline', next);
  await p.addInitScript((key) => {
    let ctl; const say = (s) => ctl.enqueue(new TextEncoder().encode(s + '\r\n')); window.heard = [];
    const port = { getInfo: () => ({ usbVendorId: 0x303a, usbProductId: 0x1001 }), async open() { this.readable = new ReadableStream({ start(c) { ctl = c; } });
      this.writable = new WritableStream({ write(d) { for (const l of new TextDecoder().decode(d).split('\n').filter(Boolean)) { window.heard.push(l); setTimeout(async () => {
        if (l === 'HELLO') say('MINI mouse|1.0|AB12|1'); else if (l.startsWith('GLO ')) say('OK GLO'); else if (l === 'KEY') say('KEY ' + key); else if (l === 'SCAN') { say('NET -50|6|0|HOME'); say('NET -80|1|1|CAFE'); say('END SCAN'); }
        else if (l.startsWith('WIFI ')) { say('OK WIFI'); say('LINK LOST|8'); await window.boardOnline(); say('LINK ONLINE|'); } else if (l.startsWith('SPEED')) say('OK SPEED 4'); else if (l === 'INFO') say('INFO: mouse 1.0'); else say('ERR what?'); }, 20); } } }); }, async close() {}, async setSignals() {} };
    Object.defineProperty(navigator, 'serial', { value: { getPorts: async () => [port], requestPort: async () => port, addEventListener() {} } });
  }, key);
  await p.goto(U + '/mini/'); await p.waitForSelector('.prog');
  const at = (id) => p.locator('.prog').nth(ids.indexOf(id)); const ids = (await (await fetch(U + '/mini/programs.json')).json()).programs.map((x) => x.id); ok('five programs', await p.locator('.prog').count() === 5 && ids.join() === 'mouse,buddy,glovia,air,factory');
  const sw = p.locator('input[role=switch]');
  ok('ours can sync, factory not', !(await sw.nth(0).isDisabled()) && !(await sw.nth(1).isDisabled()) && !(await sw.nth(2).isDisabled()) && !(await sw.nth(3).isDisabled()) && await sw.nth(4).isDisabled());
  ok('factory says why', /not possible/.test(await p.locator('.sw').nth(4).textContent()));
  ok('no wifi step while it is off', !(await p.locator('#wifibox').isVisible())); if (out) await p.screenshot({ path: out + '/page-usb.png', fullPage: true });
  await sw.nth(0).click(); ok('switching on', /\+ WIFI SYNC/.test(await p.textContent('#flash')) && await p.locator('#wifibox').isVisible());
  await at('factory').locator('input[type=radio]').evaluate((e) => e.click()); ok('factory: no wifi in the button', (await p.textContent('#flash')) === 'FLASH FACTORY.BIN OVER USB');
  await at('mouse').locator('input[type=radio]').evaluate((e) => e.click());
  await at('glovia').locator('input[type=radio]').evaluate((e) => e.click()); ok('Glovia: wifi step without sync', await p.locator('#wifibox').isVisible() && /clock and the weather/.test(await p.textContent('#why')) && (await p.textContent('#flash')) === 'FLASH GLOVIA.EXE OVER USB');
  await p.click('#glolink'); await p.waitForFunction(() => /no Glovia in this browser/.test(document.querySelector('[data-prog=glovia] .cst').textContent)); const code = 'ABCDEFGHJKLMNPQRSTUVWXYZ'.replace(/[IO]/g, '2'); await p.evaluate((c) => localStorage.setItem('glovia.code', JSON.stringify(c)), code);
  await p.click('#glolink'); await p.waitForFunction(() => /^Linked/.test(document.querySelector('[data-prog=glovia] .cst').textContent)); ok('Glovia: linked, code not in the log', (await p.evaluate(() => window.heard)).includes('GLO ' + code) && !(await p.textContent('#log')).includes(code)); if (out) await p.screenshot({ path: out + '/page-glovia.png', fullPage: true });
  await at('mouse').locator('input[type=radio]').evaluate((e) => e.click());
  await p.click('#scan'); await p.waitForSelector('#nets button'); ok('two networks', await p.locator('#nets button').count() === 2);
  await p.locator('#nets button').first().click(); await p.fill('#pass', 'secret123'); await p.click('#join'); await p.waitForFunction(() => /online/i.test(document.getElementById('wst').textContent)); 
  ok('password went over the cable', (await p.evaluate(() => window.heard)).includes('WIFI HOME\tsecret123'));
  ok('key is not in the log', !(await p.textContent('#log')).includes(key) && !(await p.textContent('#log')).includes('secret123'));
  await p.waitForFunction(() => !document.getElementById('send').disabled); await sw.nth(1).click(); ok('send button', (await p.textContent('#send')) === 'SEND BUDDY.EXE OVER WIFI');
  if (out) await p.screenshot({ path: out + '/page-wifi.png', fullPage: true });
  await p.click('#send'); await p.waitForTimeout(800); const w = await next(); ok('the board is told', w.app === 'buddy' && w.path === '/mini/programs/buddy/buddy-wifi.bin');
  const f = await fetch(U + w.path); const d = Buffer.from(await f.arrayBuffer()); ok('the file is right, never cached', d.length === w.size && require('crypto').createHash('md5').update(d).digest('hex') === w.md5 && f.headers.get('cache-control') === 'no-store');
  Object.assign(board, { app: 'buddy', v: w.ver, done: w.n }); ok('told once', (await next()).n === 0);
  await p.waitForFunction(() => /over WiFi\./.test(document.getElementById('state').textContent), null, { timeout: 15000 }); ok('the page sees it', true);
  const post = (k, app) => fetch(U + '/api/mini/send', { method: 'POST', headers: { 'x-mini-key': k }, body: JSON.stringify({ app }) }).then((r) => r.status);
  ok('factory over wifi refused', await post(key, 'factory') === 400); ok('unknown key refused', await post('0'.repeat(32), 'mouse') === 404); ok('no key refused', await post('x', 'mouse') === 401);
  const ph = await (await b.newContext({ viewport: { width: 390, height: 844 } })).newPage(); await ph.route('**fonts.g**', (r) => r.abort()); await ph.addInitScript(() => { delete Navigator.prototype.serial; });
  await ph.goto(U + '/mini/#k=' + key); await ph.waitForFunction(() => /online/.test(document.getElementById('wst').textContent)); await ph.locator('input[role=switch]').first().click();
  ok('phone: can send, key gone from the address', !(await ph.locator('#send').isDisabled()) && !ph.url().includes(key)); ok('phone: nothing sticks out', await ph.evaluate(() => document.documentElement.scrollWidth <= innerWidth)); if (out) await ph.screenshot({ path: out + '/page-phone.png', fullPage: true });
  await b.close(); console.log(bad ? bad + ' FAILED' : 'all good'); process.exit(bad ? 1 : 0);
})();
