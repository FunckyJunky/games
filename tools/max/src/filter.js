// filter.js: how the picture is graded. Only Claude chooses, like a director: Max and DOOS live inside the picture and never notice. A few moments of the story bring their own.
const $ = (id) => document.getElementById(id);
export const FILTERS = ['noir', 'vhs', 'nachtzicht', 'alarm', 'droom', 'koorts', 'oudefilm', 'onderwater'];
let tot = 0, nu = '';
/** naam: one of FILTERS, or nothing. sec: how long, in seconds of the show (t) */
export function filter(naam, t = 0, sec = 25) { nu = FILTERS.includes(naam) ? naam : ''; tot = t + sec; const b = $('beeld'), l = $('laag'); for (const f of FILTERS) { b.classList.toggle('f-' + f, f === nu); l.classList.toggle('f-' + f, f === nu); } l.classList.toggle('aan', !!nu); }
export const filterFrame = (t) => { if (nu && t > tot) filter(''); };
export const filterNu = () => nu;
