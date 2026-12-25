// beats-worker.js: finds the beats of a song away from the screen, so that nothing stands still meanwhile (music.js)
import { measure } from './beats.js?1';
onmessage = async e => { let r = null; try { r = await measure(e.data.d, e.data.R); } catch { } postMessage({ n: e.data.n, r }); };
