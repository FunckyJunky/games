// music_config.h: MUSIC-CUBE's name, version and update address (core/config.h includes this when it's there)
// MUSIC-CUBE is built from ERROR-CUBE's files (symlinked), but it is only the MP3 player: its own screens in
// src/music (no ERROR-DOS menu, apps or effects). Loaded by ERROR-BIOS like the other cube firmwares.
#pragma once
#define MUSIC_CUBE 1
#define FW_NAME "MUSIC-CUBE"
#define FW_ID "music"                                // its id in ERROR-BIOS's list (public/cube/bios/catalog.json)
#define CUBE_VERSION "1.0"
#define FW_INFO_PATH "/music/flash/firmware.json"     // newest MUSIC-CUBE: {ver, path, size, md5, notes}
