// key.js: the code on the FunKey -> the key -> the id of its page. The same sums as tools/myfunkey/link.h and src/fk.js
const AL = '0123456789abcdefghjkmnpqrstvwxyz', te = new TextEncoder();
export async function keyOf(code) {
  const k = await crypto.subtle.importKey('raw', te.encode(code), 'PBKDF2', false, ['deriveBits']);
  return [...new Uint8Array(await crypto.subtle.deriveBits({ name: 'PBKDF2', hash: 'SHA-256', salt: te.encode('error.blue funkey'), iterations: 50000 }, k, 256))].map((x) => x.toString(16).padStart(2, '0')).join('');
}
export async function idOf(hex) {
  const h = new Uint8Array(await crypto.subtle.digest('SHA-256', Uint8Array.from(hex.match(/../g), (x) => parseInt(x, 16))));
  let n = 0n; for (let i = 0; i < 10; i++) n = (n << 8n) | BigInt(h[i]);
  return Array.from({ length: 16 }, (_, i) => AL[Number((n >> BigInt(75 - 5 * i)) & 31n)]).join('');
}
