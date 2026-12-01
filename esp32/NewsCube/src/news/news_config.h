// news_config.h: NEWS-CUBE's name, version and update address (core/config.h includes this when it's there)
// NEWS-CUBE is built from ERROR-CUBE's files (symlinked), but since 1.2 it is only the paper (the NEWS web app,
// public/cube/apps/news.js): no ERROR-DOS menu, apps, boot text or effects. Its own screens: src/news/news.cpp.
#pragma once
#define NEWS_CUBE 1
#define FW_NAME "NEWS-CUBE"
#define FW_ID "news"                                 // its id in ERROR-BIOS's list (public/cube/bios/catalog.json)
#define CUBE_VERSION "1.3.4"
#define FW_INFO_PATH "/news/flash/firmware.json"      // newest NEWS-CUBE: {ver, path, size, md5, notes}
#define NEWS_APP "news"                               // the web app it starts in (public/cube/apps/apps.json)
