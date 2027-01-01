/* nvs.js - makes the dock's saved settings (ESP-IDF NVS partition, format version 2, namespace "dock") in the browser,
   so the flasher can put the WiFi and the choices on the dock together with its firmware. The keys are the ones
   esp32/DockInstaller/main/wifi.c reads in load(): ssid, pass (text), apps, fw, news (u8). Nothing is sent anywhere. */
export const NVS_ADDR = 0x9000, NVS_SIZE = 0x6000;      // as in esp32/DockInstaller/partitions.csv

const PAGE = 4096, ENTRY = 32;
const TAB = Array.from({ length: 256 }, (_, n) => { for (let k = 0; k < 8; k++) n = n & 1 ? (n >>> 1) ^ 0xEDB88320 : n >>> 1; return n >>> 0; });
// esp_rom_crc32_le(0xFFFFFFFF, ...)
function crc(...chunks) { let c = 0; for (const b of chunks) for (const x of b) c = TAB[(c ^ x) & 255] ^ (c >>> 8); return (c ^ 0xFFFFFFFF) >>> 0; }
const utf8 = s => new TextEncoder().encode(s);

export function checkWifi(ssid, pass) {
  const s = utf8(ssid).length, p = utf8(pass).length;
  if (!s) return 'Type the name of your WiFi.';
  if (s > 32) return 'A WiFi name has at most 32 characters.';
  if (p && (p < 8 || p > 63)) return 'A WiFi password has 8 to 63 characters.';
  return '';
}

export function dockNvs({ ssid, pass, apps, news, fw }) {
  const bad = checkWifi(ssid, pass);
  if (bad) throw new Error(bad);
  const out = new Uint8Array(NVS_SIZE).fill(0xFF), dv = new DataView(out.buffer);
  dv.setUint32(0, 0xFFFFFFFE, true);                    // page in use
  dv.setUint32(4, 0, true);                             // page number
  out[8] = 0xFE;                                        // format version 2
  dv.setUint32(28, crc(out.subarray(4, 28)), true);
  let n = 0;
  const entry = (ns, type, span, key, fill) => {
    const at = 64 + n * ENTRY, e = out.subarray(at, at + ENTRY);
    e[0] = ns; e[1] = type; e[2] = span; e[3] = 0xFF;
    e.fill(0, 8, 24); e.set(utf8(key), 8);
    fill(e, at);
    dv.setUint32(at + 4, crc(e.subarray(0, 4), e.subarray(8)), true);
    for (let i = n; i < n + span; i++) out[32 + (i >> 2)] &= ~(1 << ((i & 3) * 2));   // entry written: bits 10
    n += span;
  };
  const u8 = (ns, key, v) => entry(ns, 0x01, 1, key, e => { e[24] = v; });
  const str = (key, s) => {
    const d = new Uint8Array([...utf8(s), 0]);
    entry(1, 0x21, 1 + Math.ceil(d.length / ENTRY), key, (e, at) => {
      dv.setUint16(at + 24, d.length, true);
      dv.setUint32(at + 28, crc(d), true);
      out.set(d, at + ENTRY);
    });
  };
  u8(0, 'dock', 1);                                     // the namespace
  str('ssid', ssid);
  str('pass', pass);
  u8(1, 'apps', apps ? 1 : 0);
  u8(1, 'fw', fw ? 1 : 0);
  u8(1, 'news', news ? 1 : 0);
  return out;
}
