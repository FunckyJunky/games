// node tools/kast.mjs FOLDER KEY : packs "Mijn boekenkast" into public/kast/ for error.blue/kast
// FOLDER holds the files of the private artifact (index.html, *.js, covers/, beelden/). This repository is public, so the
// page goes in encrypted (AES-GCM, key from KEY by PBKDF2) and only opens with the link that has KEY behind the #.
// Never put KEY in this repository: it stands in web.txt in the private artifact.
import { readFileSync, writeFileSync, mkdirSync } from "node:fs";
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
html = html.replace("<script>", () => "<script>window.SINDS=" + JSON.stringify(SINDS).replace(/</g, "\\u003c") + "</script><script>");
if (/(src|href)="(covers|beelden)\//.test(html)) throw new Error("a picture is left outside");
if (!/^\s*<!doctype/i.test(html)) html = '<!doctype html><html lang="nl"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">' + html;
const ios = '<meta name="robots" content="noindex"><meta name="apple-mobile-web-app-capable" content="yes"><meta name="mobile-web-app-capable" content="yes"><meta name="apple-mobile-web-app-title" content="Kast"><meta name="apple-mobile-web-app-status-bar-style" content="black-translucent"><link rel="manifest" href="/kast/app.webmanifest"><link rel="apple-touch-icon" href="/kast/icon.png"><link rel="icon" href="/kast/icon.png">';
html = html.replace("<title>", ios + "<title>");
const salt = c.getRandomValues(new Uint8Array(16)), iv = c.getRandomValues(new Uint8Array(12));
const k = await sleutel(salt, "encrypt");
const enc = Buffer.from(await c.subtle.encrypt({ name: "AES-GCM", iv }, k, new TextEncoder().encode(html)));
mkdirSync("public/kast", { recursive: true });
writeFileSync("public/kast/kast.bin", Buffer.concat([salt, iv, enc]));
console.log("public/kast/kast.bin", Math.round((enc.length + 28) / 1024) + " KB");
