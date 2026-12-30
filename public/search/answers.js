// How SEEK reads the answers of the search services. Used by the server (src/seek.js), and by the page when this browser
// asks a service itself because the site is at that service's free limit.
const ENT = { amp: "&", lt: "<", gt: ">", quot: '"', apos: "'", nbsp: " ", hellip: "…", ndash: "–", mdash: "—" };
export function plain(s, max = 320) {
  const t = String(s ?? "").replace(/<[^>]*>/g, "")
    .replace(/&(#x[0-9a-f]+|#\d+|[a-z]+);/gi, (m, e) => {
      if (e[0] !== "#") return ENT[e.toLowerCase()] ?? m;
      const n = /^#x/i.test(e) ? parseInt(e.slice(2), 16) : +e.slice(1);
      return n > 0 && n < 0x110000 ? String.fromCodePoint(n) : "";
    }).replace(/\s+/g, " ").trim();
  return t.length > max ? t.slice(0, max - 1).trimEnd() + "…" : t;
}
export const link = (u) => { try { const x = new URL(u); return /^https?:$/.test(x.protocol) ? x.href : ""; } catch { return ""; } };
export const item = (t, u, d, more = {}) => ({ t: plain(t, 160), u: link(u), d: plain(d), ...more });

export const READ = {
  tavily: (j) => (Array.isArray(j.results) ? j.results.map((r) => item(r.title, r.url, r.content, { date: r.published_date || "" })) : null),
  openverse: (j) => (Array.isArray(j.results) ? j.results.map((r) => item(r.title || "Untitled", r.foreign_landing_url, "", {
    img: link(r.thumbnail || r.url), by: plain([r.creator, "CC " + (r.license || "").toUpperCase()].filter(Boolean).join(", "), 80) })) : null),
  commons: (j) => (j.query?.pages ? Object.values(j.query.pages).sort((a, b) => a.index - b.index).map((r) => {
    const i = r.imageinfo?.[0] || {}, m = i.extmetadata || {};
    return item(r.title.replace(/^File:|\.\w+$/g, ""), i.descriptionurl || "https://commons.wikimedia.org/wiki/" + encodeURIComponent(r.title), "", {
      img: link(i.thumburl || i.url), by: plain([m.Artist?.value, m.LicenseShortName?.value].filter(Boolean).join(", "), 80) });
  }) : j.error ? null : []),
};
