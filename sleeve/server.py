"""
SLEEVE - YouTube link -> MP3 with album art.

Run:  python server.py   (or double-click start.bat on Windows)
Then open http://localhost:5055

With config.json (site + key) it also opens a Cloudflare quick tunnel and tells
error.blue where it is, so error.blue/sleeve works from anywhere while this runs.
Run with --local to skip that.
"""
import io
import os
import re
import sys
import hmac
import json
import time
import atexit
import tarfile
import platform
import uuid
import shutil
import socket
import threading
import subprocess
import urllib.error
import urllib.request
import webbrowser

from flask import Flask, request, jsonify, send_file, send_from_directory, abort
from PIL import Image, ImageOps, ImageStat
from mutagen.id3 import ID3, ID3NoHeaderError, TIT2, TPE1, TALB, TDRC, APIC
import yt_dlp

APP_DIR = os.path.dirname(os.path.abspath(__file__))
WORK_DIR = os.path.join(APP_DIR, "work")
STATIC_DIR = os.path.join(APP_DIR, "static")
BIN_DIR = os.path.join(APP_DIR, "bin")
PORT = int(os.environ.get("SLEEVE_PORT", "5055"))           # this computer's page
TUNNEL_PORT = int(os.environ.get("SLEEVE_TUNNEL_PORT", "5056"))  # what the tunnel talks to (key required)
JOB_TTL = 60 * 60  # finished files are kept for 1 hour
MAX_COVER = 1400   # max cover side in px
UA = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
      "(KHTML, like Gecko) Chrome/131.0 Safari/537.36")

os.makedirs(WORK_DIR, exist_ok=True)


def load_config():
    try:
        with open(os.path.join(APP_DIR, "config.json"), encoding="utf-8") as f:
            c = json.load(f)
    except Exception:
        c = {}
    c["site"] = (os.environ.get("SLEEVE_SITE") or c.get("site") or "https://error.blue").rstrip("/")
    return c


CONFIG = load_config()
KEY = CONFIG.get("key") or ""
URL_RE = re.compile(r"^https?://", re.I)


# ---------------------------------------------------------------- tools ----
def find_ffmpeg():
    p = shutil.which("ffmpeg")
    if p:
        return p
    try:
        import imageio_ffmpeg
        return imageio_ffmpeg.get_ffmpeg_exe()
    except Exception:
        return None


def find_deno():
    try:
        from deno import find_deno_bin
        p = find_deno_bin()
        if p and os.path.exists(p):
            return p
    except Exception:
        pass
    return shutil.which("deno")


FFMPEG = find_ffmpeg()
DENO = find_deno()


def ydl_opts(**extra):
    o = {
        "quiet": True,
        "no_warnings": True,
        "noplaylist": True,
        "noprogress": True,
        "retries": 3,
        "socket_timeout": 20,
    }
    if FFMPEG:
        o["ffmpeg_location"] = FFMPEG
    if DENO:
        o["js_runtimes"] = {"deno": {"path": DENO}}
    o.update(extra)
    return o


# ------------------------------------------------------------- metadata ----
_JUNK = re.compile(
    r"\s*[\(\[\{【][^\)\]\}】]*?\b(official|video|audio|lyrics?|visuali[sz]er|"
    r"hd|hq|4k|mv|m/v|clip officiel|videoclip|full song)\b[^\)\]\}】]*[\)\]\}】]",
    re.I,
)
_SEP = re.compile(r"\s+[-–—]\s+")


def clean_title(t):
    t = _JUNK.sub("", t or "")
    t = re.sub(r"\s*\|\s*.*$", "", t)          # "Song | Some Channel"
    return re.sub(r"\s{2,}", " ", t).strip(" -–—")


def clean_uploader(u):
    u = re.sub(r"\s*-\s*Topic$", "", u or "")
    u = re.sub(r"VEVO$", "", u)
    return u.strip()


def guess_tags(info):
    raw_title = info.get("title") or ""
    track = info.get("track")
    artist = info.get("artist") or (info.get("artists") or [None])[0] \
        or (info.get("creators") or [None])[0]
    album = info.get("album") or ""
    year = info.get("release_year") or ""
    if not year and info.get("upload_date"):
        year = str(info["upload_date"])[:4]

    if track and artist:
        title = track
    else:
        cleaned = clean_title(raw_title)
        parts = _SEP.split(cleaned, maxsplit=1)
        if len(parts) == 2 and not artist:
            artist, title = parts[0].strip(), parts[1].strip()
        else:
            title = cleaned
            artist = artist or clean_uploader(info.get("uploader") or info.get("channel"))
    return {
        "title": title or raw_title,
        "artist": artist or "",
        "album": album,
        "year": str(year or ""),
    }


def thumb_candidates(info):
    urls = []
    if info.get("thumbnail"):
        urls.append(info["thumbnail"])
    thumbs = info.get("thumbnails") or []
    # yt-dlp sorts worst -> best; walk best first, prefer jpg over webp
    def score(t):
        return ((t.get("width") or 0) * (t.get("height") or 0), t.get("preference") or 0,
                1 if ".jpg" in (t.get("url") or "") else 0)
    for t in sorted(thumbs, key=score, reverse=True):
        u = t.get("url")
        if u and u not in urls:
            urls.append(u)
    vid = info.get("id")
    if info.get("extractor_key", "").lower().startswith("youtube") and vid:
        for name in ("maxresdefault.jpg", "sddefault.jpg", "hqdefault.jpg"):
            u = f"https://i.ytimg.com/vi/{vid}/{name}"
            if u not in urls:
                urls.append(u)
    return urls[:8]


def fetch_bytes(url, limit=15 * 1024 * 1024):
    req = urllib.request.Request(url, headers={"User-Agent": UA})
    with urllib.request.urlopen(req, timeout=15) as r:
        data = r.read(limit + 1)
    if len(data) > limit:
        raise ValueError("image too large")
    return data


# --------------------------------------------------------------- covers ----
def trim_bars(im):
    """Remove black letterbox / pillarbox bars that YouTube thumbnails often have."""
    g = im.convert("L")
    scale = 1.0
    if g.width > 320:
        scale = g.width / 320
        g = g.resize((320, max(1, round(g.height / scale))))
    w, h = g.size

    def dark(box):
        return ImageStat.Stat(g.crop(box)).extrema[0][1] < 30

    top = 0
    while top < h // 2 and dark((0, top, w, top + 1)):
        top += 1
    bottom = h
    while bottom > top + 1 and dark((0, bottom - 1, w, bottom)):
        bottom -= 1
    left = 0
    while left < w // 2 and dark((left, top, left + 1, bottom)):
        left += 1
    right = w
    while right > left + 1 and dark((right - 1, top, right, bottom)):
        right -= 1

    cw, ch = right - left, bottom - top
    if cw > w * 0.97 and ch > h * 0.97:
        return im                      # nothing worth trimming
    if cw < w * 0.3 or ch < h * 0.3:
        return im                      # probably just a dark image, leave it
    inset = 2
    box = (
        min(im.width, round(left * scale) + inset),
        min(im.height, round(top * scale) + inset),
        max(0, round(right * scale) - inset),
        max(0, round(bottom * scale) - inset),
    )
    if box[2] - box[0] < 16 or box[3] - box[1] < 16:
        return im
    return im.crop(box)


def open_image(data):
    im = Image.open(io.BytesIO(data))
    im = ImageOps.exif_transpose(im)
    if im.mode in ("RGBA", "LA", "P"):
        im = im.convert("RGBA")
        bg = Image.new("RGB", im.size, (0, 0, 0))
        bg.paste(im, mask=im.split()[-1])
        im = bg
    return im.convert("RGB")


def square_crop(im, pos=50.0):
    w, h = im.size
    s = min(w, h)
    pos = max(0.0, min(100.0, float(pos))) / 100.0
    if w > h:
        x = round((w - s) * pos)
        return im.crop((x, 0, x + s, s))
    if h > w:
        y = round((h - s) * pos)
        return im.crop((0, y, s, y + s))
    return im


def to_jpeg(im, quality=92):
    if max(im.size) > MAX_COVER:
        im = im.copy()
        im.thumbnail((MAX_COVER, MAX_COVER), Image.LANCZOS)
    buf = io.BytesIO()
    im.save(buf, "JPEG", quality=quality, optimize=False, progressive=False)
    return buf.getvalue()


# ----------------------------------------------------------- info cache ----
INFO = {}            # video id -> {"info": dict, "thumb": jpeg bytes (trimmed) or None, "t": time}
INFO_LOCK = threading.Lock()


def get_thumb(vid):
    """Trimmed (not cropped) thumbnail JPEG for a video id, cached."""
    with INFO_LOCK:
        entry = INFO.get(vid)
    if not entry:
        return None
    if entry.get("thumb") is not None:
        return entry["thumb"]
    for url in thumb_candidates(entry["info"]):
        try:
            im = trim_bars(open_image(fetch_bytes(url)))
            if im.width < 200:         # skip tiny placeholder images
                continue
            entry["thumb"] = to_jpeg(im, 94)
            return entry["thumb"]
        except Exception:
            continue
    entry["thumb"] = b""
    return b""


# ----------------------------------------------------------------- jobs ----
JOBS = {}
JOBS_LOCK = threading.Lock()
SLOTS = threading.Semaphore(2)   # max 2 conversions at the same time


def set_job(jid, **kw):
    with JOBS_LOCK:
        JOBS[jid].update(kw)


def safe_filename(s, fallback="audio"):
    s = re.sub(r'[\\/:*?"<>|\x00-\x1f]', "", s or "").strip(" .")
    s = re.sub(r"\s{2,}", " ", s)
    return (s or fallback)[:150]


def cleanup_old():
    now = time.time()
    with JOBS_LOCK:
        for jid, j in list(JOBS.items()):
            if now - j["created"] > JOB_TTL:
                shutil.rmtree(j["dir"], ignore_errors=True)
                JOBS.pop(jid, None)
    for name in os.listdir(WORK_DIR):          # leftovers from earlier runs
        p = os.path.join(WORK_DIR, name)
        if name not in JOBS and os.path.isdir(p) and now - os.path.getmtime(p) > JOB_TTL:
            shutil.rmtree(p, ignore_errors=True)


def parse_hms(s):
    try:
        h, m, sec = s.split(":")
        return int(h) * 3600 + int(m) * 60 + float(sec)
    except Exception:
        return None


def friendly_error(e):
    msg = re.sub(r"\x1b\[[0-9;]*m", "", str(e))
    msg = re.sub(r"^ERROR:\s*", "", msg)
    msg = re.sub(r"^\[[^\]]+\]\s*[\w-]+:\s*", "", msg)
    msg = re.split(r";\s*please report this issue", msg)[0]
    msg = re.sub(r"\s*\(caused by .*$", "", msg)
    low = msg.lower()
    if any(k in low for k in ("unable to connect", "getaddrinfo", "timed out", "connection refused",
                               "name or service not known", "network is unreachable")):
        return "Couldn't reach YouTube. Check your internet connection and try again."
    if "confirm your age" in low or "age-restricted" in low:
        return "This video is age-restricted, so YouTube won't hand it over without a signed-in account."
    if "private video" in low:
        return "This video is private."
    if "video unavailable" in low:
        return "This video is unavailable (removed, blocked in your country, or the link is wrong)."
    if "unsupported url" in low:
        return "That doesn't look like a link SLEEVE can read. Paste a YouTube video link."
    if "sign in to confirm you" in low and "bot" in low:
        return ("YouTube is asking for a bot check. Wait a while and try again, "
                "or restart SLEEVE so it updates yt-dlp.")
    return msg.split("\n")[0][:400]


def run_job(jid, url, tags, bitrate, cover_jpeg):
    job_dir = JOBS[jid]["dir"]
    with SLOTS:
        try:
            # 1) download best audio
            set_job(jid, stage="download", progress=0.0)

            def hook(d):
                if d.get("status") == "downloading":
                    total = d.get("total_bytes") or d.get("total_bytes_estimate") or 0
                    if total:
                        set_job(jid, progress=min(1.0, d.get("downloaded_bytes", 0) / total))
                elif d.get("status") == "finished":
                    set_job(jid, progress=1.0)

            opts = ydl_opts(
                format="bestaudio/best",
                outtmpl=os.path.join(job_dir, "source.%(ext)s"),
                progress_hooks=[hook],
            )
            with yt_dlp.YoutubeDL(opts) as ydl:
                info = ydl.extract_info(url, download=True)
                src = info.get("requested_downloads", [{}])[0].get("filepath") \
                    or ydl.prepare_filename(info)
            if not src or not os.path.exists(src):
                raise RuntimeError("Download finished but the audio file is missing.")
            duration = info.get("duration")

            # 2) convert to mp3
            if not FFMPEG:
                raise RuntimeError("ffmpeg not found. Run: pip install imageio-ffmpeg")
            set_job(jid, stage="convert", progress=0.0 if duration else None)
            out = os.path.join(job_dir, "out.mp3")
            cmd = [FFMPEG, "-hide_banner", "-nostdin", "-y", "-i", src,
                   "-vn", "-map", "0:a:0", "-map_metadata", "-1",
                   "-c:a", "libmp3lame", "-b:a", f"{bitrate}k",
                   "-progress", "pipe:1", "-nostats", "-loglevel", "error", out]
            proc = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                    text=True, encoding="utf-8", errors="replace")
            err_lines = []
            t = threading.Thread(target=lambda: err_lines.extend(proc.stderr), daemon=True)
            t.start()
            for line in proc.stdout:
                if duration and line.startswith("out_time="):
                    sec = parse_hms(line.split("=", 1)[1].strip())
                    if sec is not None:
                        set_job(jid, progress=max(0.0, min(1.0, sec / duration)))
            proc.wait()
            t.join(timeout=2)
            if proc.returncode != 0 or not os.path.exists(out):
                raise RuntimeError("ffmpeg failed: " + "".join(err_lines)[-300:])
            try:
                os.remove(src)
            except OSError:
                pass

            # 3) tags + album art
            set_job(jid, stage="tag", progress=None)
            try:
                id3 = ID3(out)
            except ID3NoHeaderError:
                id3 = ID3()
            for key in ("TIT2", "TPE1", "TALB", "TDRC", "APIC"):
                id3.delall(key)
            if tags["title"]:
                id3.add(TIT2(encoding=3, text=tags["title"]))
            if tags["artist"]:
                id3.add(TPE1(encoding=3, text=tags["artist"]))
            if tags["album"]:
                id3.add(TALB(encoding=3, text=tags["album"]))
            if tags["year"]:
                id3.add(TDRC(encoding=3, text=tags["year"]))
            if cover_jpeg:
                id3.add(APIC(encoding=3, mime="image/jpeg", type=3, desc="Cover", data=cover_jpeg))
            id3.save(out, v2_version=3)   # v2.3 = best compatibility (Windows, car stereos, iTunes)

            name = tags["title"] if not tags["artist"] else f'{tags["artist"]} - {tags["title"]}'
            set_job(jid, stage="done", progress=1.0, file=out,
                    filename=safe_filename(name) + ".mp3", size=os.path.getsize(out))
        except Exception as e:
            print(f"[job {jid}] error: {e}", file=sys.stderr)
            set_job(jid, stage="error", error=friendly_error(e))


# ------------------------------------------------------------------ web ----
app = Flask(__name__, static_folder=None)
app.config["MAX_CONTENT_LENGTH"] = 25 * 1024 * 1024


@app.get("/")
def index():
    return send_from_directory(STATIC_DIR, "index.html")


@app.post("/api/info")
def api_info():
    url = (request.get_json(silent=True) or {}).get("url", "").strip()
    if not URL_RE.match(url):
        return jsonify(error="Paste a full link starting with https://"), 400
    try:
        with yt_dlp.YoutubeDL(ydl_opts(skip_download=True)) as ydl:
            info = ydl.extract_info(url, download=False)
    except Exception as e:
        return jsonify(error=friendly_error(e)), 400
    if info.get("_type") == "playlist" or info.get("entries") is not None:
        return jsonify(error="That's a playlist link. Paste a link to a single video."), 400
    if info.get("is_live"):
        return jsonify(error="Live streams can't be converted while they're live."), 400

    vid = re.sub(r"[^A-Za-z0-9_-]", "_", f'{info.get("extractor_key", "x")}-{info.get("id")}')[:100]
    with INFO_LOCK:
        INFO[vid] = {"info": info, "thumb": None, "t": time.time()}
        if len(INFO) > 200:   # keep the cache small
            for k in sorted(INFO, key=lambda k: INFO[k]["t"])[:50]:
                INFO.pop(k, None)
    return jsonify(
        id=vid,
        url=info.get("webpage_url") or url,
        source_title=info.get("title"),
        channel=clean_uploader(info.get("uploader") or info.get("channel") or ""),
        duration=info.get("duration"),
        tags=guess_tags(info),
    )


@app.get("/api/thumb/<vid>")
def api_thumb(vid):
    data = get_thumb(vid)
    if not data:
        abort(404)
    resp = send_file(io.BytesIO(data), mimetype="image/jpeg")
    resp.headers["Cache-Control"] = "max-age=3600"
    return resp


@app.post("/api/convert")
def api_convert():
    cleanup_old()
    f = request.form
    url = f.get("url", "").strip()
    vid = f.get("id", "")
    if not URL_RE.match(url):
        return jsonify(error="Missing link."), 400
    tags = {k: (f.get(k) or "").strip()[:300] for k in ("title", "artist", "album", "year")}
    if not tags["title"]:
        tags["title"] = "Untitled"
    bitrate = f.get("bitrate", "320")
    if bitrate not in ("128", "192", "256", "320"):
        bitrate = "320"
    cover_src = f.get("cover", "thumb")        # thumb | custom | none
    crop = f.get("crop", "square")             # square | original
    try:
        pos = float(f.get("pos", "50"))
    except ValueError:
        pos = 50.0

    cover_jpeg = None
    try:
        im = None
        if cover_src == "custom" and "cover_file" in request.files:
            im = open_image(request.files["cover_file"].read())
        elif cover_src == "thumb":
            data = get_thumb(vid)
            if data:
                im = open_image(data)
        if im is not None:
            if crop == "square":
                im = square_crop(im, pos)
            cover_jpeg = to_jpeg(im)
    except Exception as e:
        return jsonify(error=f"Couldn't read that image: {e}"), 400

    jid = uuid.uuid4().hex[:12]
    job_dir = os.path.join(WORK_DIR, jid)
    os.makedirs(job_dir, exist_ok=True)
    with JOBS_LOCK:
        JOBS[jid] = {"dir": job_dir, "created": time.time(), "stage": "queued", "progress": 0.0}
    threading.Thread(target=run_job, args=(jid, url, tags, bitrate, cover_jpeg), daemon=True).start()
    return jsonify(job=jid)


@app.get("/api/job/<jid>")
def api_job(jid):
    with JOBS_LOCK:
        j = JOBS.get(jid)
        if not j:
            return jsonify(error="Job not found (it may have expired)."), 404
        return jsonify({k: j.get(k) for k in ("stage", "progress", "error", "filename", "size")})


@app.get("/api/file/<jid>")
def api_file(jid):
    with JOBS_LOCK:
        j = JOBS.get(jid)
    if not j or j.get("stage") != "done" or not os.path.exists(j.get("file", "")):
        abort(404)
    return send_file(j["file"], mimetype="audio/mpeg", as_attachment=True,
                     download_name=j["filename"])


@app.get("/api/ping")
def api_ping():
    return jsonify(ok=True)


@app.get("/api/remote")
def api_remote():
    """For this computer's page only: the phone link + QR code and the tunnel's state."""
    if request.environ.get("sleeve.tunnel"):
        abort(404)
    link = f'{CONFIG["site"]}/sleeve/#key={KEY}' if KEY else None
    qr = None
    if link:
        try:
            import qrcode
            import qrcode.image.svg
            img = qrcode.make(link, image_factory=qrcode.image.svg.SvgPathImage, border=2)
            qr = img.to_string(encoding="unicode")
        except Exception:
            qr = None
    with REMOTE_LOCK:
        r = dict(REMOTE)
    return jsonify(site=CONFIG["site"] + "/sleeve", link=link, qr=qr, **r)


@app.get("/api/status")
def api_status():
    return jsonify(ytdlp=yt_dlp.version.__version__, ffmpeg=bool(FFMPEG), deno=bool(DENO))


# --------------------------------------------------------------- remote ----
# error.blue/sleeve -> the site's Worker -> a Cloudflare quick tunnel -> 127.0.0.1:TUNNEL_PORT (key required)
REMOTE = {"state": "off", "msg": "", "url": None}
REMOTE_LOCK = threading.Lock()
STOPPING = threading.Event()


def set_remote(**kw):
    with REMOTE_LOCK:
        REMOTE.update(kw)


class KeyRequired:
    """WSGI wrapper for the tunnel listener: every request must carry the station key."""

    def __init__(self, app):
        self.app = app

    def __call__(self, environ, start_response):
        given = environ.get("HTTP_X_SLEEVE_KEY", "")
        if not KEY or not hmac.compare_digest(given.encode(), KEY.encode()):
            start_response("403 Forbidden", [("Content-Type", "application/json")])
            return [b'{"error":"forbidden"}']
        environ["sleeve.tunnel"] = True
        return self.app(environ, start_response)


def cloudflared_path():
    p = shutil.which("cloudflared")
    if p:
        return p
    sysname, mach = platform.system(), platform.machine().lower()
    arch = "arm64" if mach in ("arm64", "aarch64") else "amd64"
    if sysname == "Windows":
        asset, exe = "cloudflared-windows-amd64.exe", "cloudflared.exe"
    elif sysname == "Darwin":
        asset, exe = f"cloudflared-darwin-{arch}.tgz", "cloudflared"
    else:
        asset, exe = f"cloudflared-linux-{arch}", "cloudflared"
    path = os.path.join(BIN_DIR, exe)
    if os.path.exists(path):
        return path
    os.makedirs(BIN_DIR, exist_ok=True)
    url = f"https://github.com/cloudflare/cloudflared/releases/latest/download/{asset}"
    set_remote(state="starting", msg="Downloading cloudflared (once, about 60 MB)…")
    print("  Downloading cloudflared for the error.blue link (once, about 60 MB)...")
    tmp = path + ".part"
    req = urllib.request.Request(url, headers={"User-Agent": "SLEEVE-station"})
    with urllib.request.urlopen(req, timeout=60) as r, open(tmp, "wb") as f:
        shutil.copyfileobj(r, f, 1024 * 1024)
    if asset.endswith(".tgz"):
        with tarfile.open(tmp) as t:
            member = next(m for m in t.getmembers() if m.name.endswith("cloudflared"))
            with t.extractfile(member) as src, open(path, "wb") as dst:
                shutil.copyfileobj(src, dst)
        os.remove(tmp)
    else:
        os.replace(tmp, path)
    os.chmod(path, 0o755)
    return path


def post_json(url, data, timeout=15):
    req = urllib.request.Request(url, data=json.dumps(data).encode(), method="POST",
                                 headers={"Content-Type": "application/json", "User-Agent": "SLEEVE-station/1"})
    try:
        with urllib.request.urlopen(req, timeout=timeout) as r:
            return r.status, json.loads(r.read() or b"{}")
    except urllib.error.HTTPError as e:
        try:
            return e.code, json.loads(e.read() or b"{}")
        except Exception:
            return e.code, {}


def register(url):
    code, body = post_json(CONFIG["site"] + "/api/sleeve/register", {"key": KEY, "url": url})
    if code == 403:
        raise RuntimeError("error.blue doesn't know this station's key (config.json).")
    if code != 200:
        raise RuntimeError(f"error.blue said {code}: {body.get('error', '')}")


def reachable(url, tries=30):
    for _ in range(tries):
        if STOPPING.is_set():
            return False
        try:
            req = urllib.request.Request(url + "/api/ping", headers={"X-Sleeve-Key": KEY, "User-Agent": "SLEEVE-station/1"})
            with urllib.request.urlopen(req, timeout=8) as r:
                if r.status == 200:
                    return True
        except Exception:
            pass
        time.sleep(2)
    return False


TUNNEL_PROC = None


def start_tunnel():
    """Starts a quick tunnel; returns (process, public url)."""
    global TUNNEL_PROC
    exe = cloudflared_path()
    set_remote(state="starting", msg="Opening the tunnel…")
    flags = subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0
    proc = subprocess.Popen([exe, "tunnel", "--no-autoupdate", "--url", f"http://127.0.0.1:{TUNNEL_PORT}"],
                            stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, stdin=subprocess.DEVNULL,
                            text=True, encoding="utf-8", errors="replace", creationflags=flags)
    TUNNEL_PROC = proc
    found = {"url": None, "ready": threading.Event(), "last": ""}

    def reader():
        for line in proc.stderr:
            found["last"] = line.strip()[-200:]
            m = re.search(r"https://[-a-z0-9]+\.trycloudflare\.com", line)
            if m and not found["url"]:
                found["url"] = m.group(0)
            if found["url"] and ("Registered tunnel connection" in line or "Connection registered" in line):
                found["ready"].set()
    threading.Thread(target=reader, daemon=True).start()
    found["ready"].wait(60)
    if not found["url"] or proc.poll() is not None:
        proc.kill()
        raise RuntimeError("cloudflared didn't open a tunnel. " + found["last"])
    return proc, found["url"]


def remote_loop():
    if not KEY or "--local" in sys.argv:
        set_remote(state="off", msg="Only on this computer (no config.json key)." if not KEY else "Started with --local.")
        return
    fixed = (os.environ.get("SLEEVE_TUNNEL_URL") or CONFIG.get("tunnel_url") or "").rstrip("/")
    if fixed:   # your own named tunnel (or a test): no quick tunnel, just say hello every minute
        while not STOPPING.is_set():
            try:
                if REMOTE["state"] != "online" and not reachable(fixed, tries=3):
                    raise RuntimeError(f"{fixed} can't be reached.")
                register(fixed)
                if REMOTE["state"] != "online":
                    print(f"  Online at {CONFIG['site']}/sleeve")
                set_remote(state="online", msg="", url=fixed)
            except Exception as e:
                set_remote(state="error", msg=str(e), url=None)
            STOPPING.wait(60)
        return
    while not STOPPING.is_set():
        proc = None
        try:
            proc, url = start_tunnel()
            set_remote(state="starting", msg="Checking the tunnel…", url=None)
            if not reachable(url):
                raise RuntimeError("The tunnel opened but can't be reached from the internet yet.")
            register(url)
            set_remote(state="online", msg="", url=url)
            print(f"  Online at {CONFIG['site']}/sleeve")
            last = time.time()
            while proc.poll() is None and not STOPPING.is_set():
                time.sleep(1)
                if time.time() - last > 60:
                    last = time.time()
                    try:
                        register(url)
                        set_remote(state="online", msg="")
                    except Exception as e:
                        set_remote(state="error", msg=f"Can't reach error.blue: {e}")
            if not STOPPING.is_set():
                set_remote(state="starting", msg="The tunnel stopped, reopening…", url=None)
        except Exception as e:
            set_remote(state="error", msg=str(e), url=None)
            print(f"  error.blue link: {e} (retrying in 30 s)", file=sys.stderr)
            STOPPING.wait(30)
        finally:
            if proc and proc.poll() is None:
                proc.kill()


def shutdown():
    STOPPING.set()
    if TUNNEL_PROC and TUNNEL_PROC.poll() is None:
        TUNNEL_PROC.kill()
    if KEY and REMOTE.get("state") == "online":
        try:
            post_json(CONFIG["site"] + "/api/sleeve/register", {"key": KEY, "url": None}, timeout=4)
        except Exception:
            pass


# ----------------------------------------------------------------- main ----
def make_server(wsgi, port):
    try:
        from waitress import create_server
        return create_server(wsgi, host="127.0.0.1", port=port, threads=8)
    except ImportError:
        from werkzeug.serving import make_server as wz
        return wz("127.0.0.1", port, wsgi, threaded=True)


def main():
    print()
    print("  SLEEVE  YouTube -> MP3 with album art")
    print(f"  yt-dlp {yt_dlp.version.__version__}  |  ffmpeg: {'ok' if FFMPEG else 'MISSING'}"
          f"  |  deno: {'ok' if DENO else 'missing (some videos may fail)'}")
    print()
    try:
        local = make_server(app, PORT)
        tunnel = make_server(KeyRequired(app), TUNNEL_PORT)
    except OSError:
        print(f"  SLEEVE is already running. Opening http://localhost:{PORT}")
        webbrowser.open(f"http://localhost:{PORT}")
        time.sleep(3)
        return
    print(f"  On this computer:  http://localhost:{PORT}")
    if KEY and "--local" not in sys.argv:
        print(f"  Anywhere (phone):  {CONFIG['site']}/sleeve   (scan the code on the page above once)")
    print("  Close this window to stop.")
    print()
    atexit.register(shutdown)

    def on_signal(signum, frame):      # Ctrl+C, kill, or the console window being closed (Windows: SIGBREAK)
        shutdown()
        os._exit(0)
    import signal
    for name in ("SIGTERM", "SIGBREAK", "SIGINT"):
        if hasattr(signal, name):
            try:
                signal.signal(getattr(signal, name), on_signal)
            except (ValueError, OSError):
                pass
    threading.Thread(target=tunnel.run if hasattr(tunnel, "run") else tunnel.serve_forever, daemon=True).start()
    threading.Thread(target=remote_loop, daemon=True).start()
    if "--no-browser" not in sys.argv:
        threading.Timer(1.0, lambda: webbrowser.open(f"http://localhost:{PORT}")).start()
    try:
        (local.run if hasattr(local, "run") else local.serve_forever)()
    except KeyboardInterrupt:
        pass
    finally:
        shutdown()


if __name__ == "__main__":
    main()
