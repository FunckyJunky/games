// tijd.js: the clock of the show. While the menu is open this clock stands still, and with it everything that waits.
let stil = 0, sinds = 0, P = false;
export const pauze = () => P, ms = () => (P ? sinds : performance.now()) - stil;
export function zetPauze(aan) { if (aan === P) return; if (aan) { sinds = performance.now(); P = true; } else { stil += performance.now() - sinds; P = false; } }
export const wait = (n) => new Promise((ok) => { const eind = ms() + n, f = () => { const o = eind - ms(); if (o <= 0) ok(); else setTimeout(f, P ? 120 : Math.max(4, o)); }; setTimeout(f, n); });
export const na = (f, n) => { wait(n).then(f); };
export const loopt = async () => { while (P || document.hidden) await new Promise((r) => setTimeout(r, 120)); };
