// news_config.h: NEWS-CUBE's name, version and update address (core/config.h includes this when it's there)
// NEWS-CUBE is all of ERROR-CUBE (the same files, symlinked), but it starts in the NEWS web app (the morning paper,
// public/cube/apps/news.js): WiFi first (scan, pick, password on the cube), then NEWS. BACK: the ERROR-DOS menu.
#pragma once
#define NEWS_CUBE 1
#define FW_NAME "NEWS-CUBE"
#define CUBE_VERSION "1.1.1"
#define FW_INFO_PATH "/news/flash/firmware.json"      // newest NEWS-CUBE: {ver, path, size, md5, notes}
#define NEWS_APP "news"                               // the web app it starts in (public/cube/apps/apps.json)
