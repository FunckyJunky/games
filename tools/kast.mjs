// node tools/kast.mjs FOLDER KEY : packs "Mijn boekenkast" into public/kast/ for error.blue/kast
// FOLDER holds the files of the private artifact (index.html, *.js, covers/, beelden/, kop/, kamer/, los/). This repository is public, so the
// page goes in encrypted (AES-GCM, key from KEY by PBKDF2) and only opens with the link that has KEY behind the #.
// Never put KEY in this repository: it stands in web.txt in the private artifact.
import { readFileSync, writeFileSync, mkdirSync, existsSync, readdirSync, rmSync } from "node:fs";
import { join } from "node:path";
import { webcrypto as c } from "node:crypto";
import { runInNewContext } from "node:vm";
import { stamp } from "./kast_sinds.mjs";
const [dir, key] = process.argv.slice(2);
if (!key || !/^[a-z0-9]{20,}$/.test(key)) { console.error("node tools/kast.mjs FOLDER KEY (20 or more small letters and digits)"); process.exit(1); }
const sleutel = async (salt, use) => c.subtle.deriveKey({ name: "PBKDF2", hash: "SHA-256", salt, iterations: 200000 }, await c.subtle.importKey("raw", new TextEncoder().encode(key), "PBKDF2", false, ["deriveKey"]), { name: "AES-GCM", length: 256 }, false, [use]);
const read = (f) => readFileSync(join(dir, f), "utf8");
const data = (f) => (f.endsWith(".svg") ? "data:image/svg+xml;base64," : "data:image/jpeg;base64,") + readFileSync(join(dir, f)).toString("base64");
let html = read("index.html").replace(/<script src="([\w-]+\.js)"><\/script>/g, (_, f) =>
  "<script>" + read(f).replace(/(["'])((?:covers|beelden)\/[\w.-]+)\1/g, (_, q, p) => q + data(p) + q).replace(/<\/script/gi, "<\\/script") + "</script>");
// The time slider: SINDS[project] = [branch, text, "v" fixed or "o" open, from, until]. It is read back from the kast.bin that
// is already here, so every new version remembers when each point came and went, whichever chat packs it.
const oldBin = await (async () => { try { const a = readFileSync("public/kast/kast.bin"); return new TextDecoder().decode(await c.subtle.decrypt({ name: "AES-GCM", iv: a.subarray(16, 28) }, await sleutel(a.subarray(0, 16), "decrypt"), a.subarray(28))); } catch (e) { if (e.code === "ENOENT") return ""; throw new Error("the kast.bin that is here does not open with this KEY: " + e.message); } })();
const SINDS = JSON.parse(process.env.KAST_SINDS ? readFileSync(process.env.KAST_SINDS, "utf8") : /<script>window\.SINDS=(.*?)<\/script>/.exec(oldBin)?.[1] || "{}"), now = Date.now(), win = {};
for (const f of ["boeken.js", "devices.js", "apps.js"]) runInNewContext(read(f), { window: win });
stamp(SINDS, [...win.BOEKEN, ...win.DEVICES, ...win.APPS], now);
// TIJD[project|step] = when a step of the process list was first packed, so the updates show a time. 0 = older than this list.
const TIJD = JSON.parse(process.env.KAST_TIJD ? readFileSync(process.env.KAST_TIJD, "utf8") : /window\.TIJD=(\{.*?\});?<\/script>/.exec(oldBin)?.[1] || "{}");
for (const b of [...win.BOEKEN, ...win.DEVICES, ...win.APPS]) for (const p of b.proces || []) TIJD[b.id + "|" + p.t] ??= now;
html = html.replace("<script>", () => "<script>window.TIJD=" + JSON.stringify(TIJD).replace(/</g, "\\u003c") + "</script><script>");
html = html.replace("<script>", () => "<script>window.SINDS=" + JSON.stringify(SINDS).replace(/</g, "\\u003c") + "</script><script>");
if (/(src|href)="(covers|beelden)\//.test(html)) throw new Error("a picture is left outside");
if (!/^\s*<!doctype/i.test(html)) html = '<!doctype html><html lang="nl"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">' + html;
const ios = '<meta name="robots" content="noindex"><meta name="apple-mobile-web-app-capable" content="yes"><meta name="mobile-web-app-capable" content="yes"><meta name="apple-mobile-web-app-title" content="Kast"><meta name="apple-mobile-web-app-status-bar-style" content="black-translucent"><link rel="manifest" href="/kast/app.webmanifest"><link rel="apple-touch-icon" href="/kast/icon.png"><link rel="icon" href="/kast/icon.png">';
html = html.replace("<title>", ios + "<title>");
// The real screenshots of a project (kop: [["kop/x-1.webp", w, h]]) stay outside the page: one encrypted file per project in public/kast/kop/.
// Its name and its iv come from the content, so an unchanged picture gives the same file again.
const sha = async (x) => Buffer.from(await c.subtle.digest("SHA-256", x)), kopKey = await c.subtle.importKey("raw", await sha(Buffer.from("kast-kop:" + key)), "AES-GCM", false, ["encrypt"]), KOPPEN = {}, keep = new Set();
mkdirSync("public/kast/kop", { recursive: true });
const pak = async (files) => {
  const parts = files.map((f) => readFileSync(join(dir, f))), plain = Buffer.concat([Buffer.from([parts.length]), ...parts.flatMap((x) => { const n = Buffer.alloc(4); n.writeUInt32BE(x.length); return [n, x]; })]);
  const h = await sha(Buffer.concat([Buffer.from("kast-kop-naam:" + key), plain])), name = h.toString("hex").slice(0, 20), iv = h.subarray(20, 32), to = "public/kast/kop/" + name + ".bin";
  if (!existsSync(to)) writeFileSync(to, Buffer.concat([iv, Buffer.from(await c.subtle.encrypt({ name: "AES-GCM", iv }, kopKey, plain))]));
  keep.add(name + ".bin"); return name;
};
for (const b of [...win.BOEKEN, ...win.DEVICES, ...win.APPS]) if (b.kop) KOPPEN[b.id] = await pak(b.kop.map(([f]) => f));
// The rooms (kamer/) and the loose 3D pictures (los/) go out the same way: PAKKEN[pack] = [file name, its pictures]. A page loads only the packs it shows.
const PAKKEN = {}, pakken = {};
if (existsSync(join(dir, "kamers.js"))) {
  runInNewContext(read("kamers.js"), { window: win }); const K = Object.keys(win.KAMERS);
  for (const k of K) pakken["kamer-" + k] = ["huis", "rij", "kaart", "muur", "kop0", "kop1", "kop2"].map((d) => `kamer/${k}-${d}.webp`);
  pakken.stalen = K.map((k) => `kamer/${k}-klein.webp`);
  for (const [s, l] of [["g", win.BOEKEN], ["d", win.DEVICES], ["a", win.APPS]]) pakken["los-" + s] = l.filter((b) => win.LOS[b.id]).map((b) => `los/${b.id}.webp`);
}
// The live 3D rooms: the models and pictures go in a pack, the engine and three.js (no names in it) stand open in public/kast/live/.
let livepad = "";
if (existsSync(join(dir, "live/kamer3d.js"))) {
  pakken.live = ["vorm.bin", "covers.webp", "disks.webp", "schermen.webp", "hout.webp", "houtn.webp", "muur.webp"].map((f) => "live/" + f); mkdirSync("public/kast/live", { recursive: true });
  for (const f of ["kamer3d.js", "three.module.min.js"]) writeFileSync("public/kast/live/" + f, readFileSync(join(dir, "live", f)));
  livepad = "/kast/live/kamer3d.js?v=" + (await sha(readFileSync(join(dir, "live/kamer3d.js")))).toString("hex").slice(0, 10);
}
for (const [n, files] of Object.entries(pakken)) PAKKEN[n] = [await pak(files), files];
for (const f of readdirSync("public/kast/kop")) if (!keep.has(f)) rmSync("public/kast/kop/" + f);
html = html.replace("<script>", () => "<script>window.KOPPEN=" + JSON.stringify(KOPPEN) + (Object.keys(PAKKEN).length ? ";window.PAKKEN=" + JSON.stringify(PAKKEN) + (livepad ? ";window.LIVEPAD=" + JSON.stringify(livepad) : "") : "") + "</script><script>");
const salt = c.getRandomValues(new Uint8Array(16)), iv = c.getRandomValues(new Uint8Array(12));
const k = await sleutel(salt, "encrypt");
const enc = Buffer.from(await c.subtle.encrypt({ name: "AES-GCM", iv }, k, new TextEncoder().encode(html)));
mkdirSync("public/kast", { recursive: true });
writeFileSync("public/kast/kast.bin", Buffer.concat([salt, iv, enc]));
console.log("public/kast/kast.bin", Math.round((enc.length + 28) / 1024) + " KB");
