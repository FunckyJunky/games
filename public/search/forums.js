// Used by the page (public/search/index.html) and by the server (src/seek.js).
// Forums: the services are asked for "... forum" and only links that look like a thread or board stay. "old" = the forum
// programs of 1998-2010 (phpBB, vBulletin, SMF, IPB, ...), "new" = Reddit, Lemmy, Hacker News, Discourse and the rest.
const OLD_FORUM = /viewtopic|viewforum|showthread|showtopic|forumdisplay|viewthread|printthread|threadview|ubbthreads|ultimatebb|yabb|postlist|\/bbs\/|[?;&](topic|board|act)=|\/(threads?|topics?)\/[^/]*\.(html?|php)|\/f\d+\/.*\d+\.html|\/list_messages\//i;
const NEW_FORUM = /(^|\.)(reddit\.com|news\.ycombinator\.com|lemmy\.\w+|stackexchange\.com|stackoverflow\.com)$/i;
const BOARD_HOST = /(^|\.)(forums?|community|boards?|discuss|discourse|gathering|talk|bbs)\./i;
const BOARD_PATH = /\/(forums?|community|discussions?|boards?|threads?|topics?|topic|onderwerp|t)\/.+/i;
export function forumOf(u) {
  try {
    const x = new URL(u), rest = x.pathname + x.search;
    if (NEW_FORUM.test(x.hostname)) return "new";
    if (OLD_FORUM.test(rest)) return "old";
    return (BOARD_HOST.test(x.hostname) && rest.length > 1) || BOARD_PATH.test(rest) ? "new" : "";
  } catch { return ""; }
}
