// Makes the globe of Glovia's star map: node land.mjs <topojson-client.js> <folder of world-atlas 2> <out folder>
// world.bin: Uint16 pairs. First the land as an even grid of dots, then coasts and borders (1:50m) as pairs of ends. europe.bin: coasts at 1:10m, for close by.
// Natural Earth is public domain; world-atlas (ISC licence) is the packing of it.
import fs from 'node:fs'; import { createRequire } from 'node:module';
const [, , lib, dir, out] = process.argv, topo = createRequire(import.meta.url)(lib), read = f => JSON.parse(fs.readFileSync(`${dir}/${f}`));
const rings = g => (g.type == 'GeometryCollection' ? g.geometries : g.type == 'FeatureCollection' ? g.features.map(f => f.geometry) : [g.geometry || g]).flatMap(g => g.type == 'Polygon' ? [g.coordinates] : g.coordinates);
const l1 = read('land-110m.json'), polys = rings(topo.feature(l1, l1.objects.land)).map(p => ({ p, b: p[0].reduce((b, [x, y]) => [Math.min(b[0], x), Math.min(b[1], y), Math.max(b[2], x), Math.max(b[3], y)], [999, 999, -999, -999]) }));
const inRing = (r, x, y) => { let c = false; for (let i = 0, j = r.length - 1; i < r.length; j = i++) if ((r[i][1] > y) != (r[j][1] > y) && x < (r[j][0] - r[i][0]) * (y - r[i][1]) / (r[j][1] - r[i][1]) + r[i][0]) c = !c; return c; };
const land = (x, y) => polys.some(({ p, b }) => x >= b[0] && x <= b[2] && y >= b[1] && y <= b[3] && inRing(p[0], x, y) && !p.slice(1).some(h => inRing(h, x, y)));
const N = 52000, dots = []; for (let i = 0; i < N; i++) { const z = 1 - (2 * i + 1) / N, la = Math.asin(z) * 180 / Math.PI, lo = ((i * 137.50776405 + 180) % 360) - 180; if (la > -60 && land(lo, la)) dots.push([lo, la]); }
const seg = (m, ok = () => true) => { const s = []; for (const l of m.coordinates) for (let i = 1; i < l.length; i++) if (Math.abs(l[i][0] - l[i - 1][0]) < 20 && ok(l[i]) && ok(l[i - 1])) s.push(l[i - 1], l[i]); return s; };
const c5 = read('countries-50m.json'), o5 = c5.objects.countries, coast = seg(topo.mesh(c5, o5, (a, b) => a === b)), edge = seg(topo.mesh(c5, o5, (a, b) => a !== b));
const pack = (pts, [x0, y0, x1, y1]) => pts.flatMap(([x, y]) => [Math.round((x - x0) / (x1 - x0) * 65535), Math.round((y - y0) / (y1 - y0) * 65535)]), W = [-180, -90, 180, 90];
fs.writeFileSync(`${out}/world.bin`, Buffer.from(new Uint16Array([dots.length & 65535, coast.length & 65535, coast.length >> 16, edge.length & 65535, edge.length >> 16, 0, ...pack(dots, W), ...pack(coast, W), ...pack(edge, W)]).buffer));
const E = [-12, 35, 42, 71], l10 = read('countries-10m.json'), o10 = l10.objects.countries, inE = ([x, y]) => x > E[0] && x < E[2] && y > E[1] && y < E[3], ec = seg(topo.mesh(l10, o10, (a, b) => a === b), inE), eb = seg(topo.mesh(l10, o10, (a, b) => a !== b), inE);
fs.writeFileSync(`${out}/europe.bin`, Buffer.from(new Uint16Array([0, ec.length & 65535, ec.length >> 16, eb.length & 65535, eb.length >> 16, 0, ...pack(ec, E), ...pack(eb, E)]).buffer));
console.log({ dots: dots.length, coast: coast.length, edge: edge.length, ec: ec.length, eb: eb.length });
