// tolk_config.h: TOLK-CUBE's name, version and update address (core/config.h includes this when it's there)
// TOLK-CUBE is built from ERROR-CUBE's files (symlinked), but it is only the dictionary: its own screens in
// src/tolk (no ERROR-DOS menu, apps or effects). Loaded by ERROR-BIOS like the other cube firmwares.
#pragma once
#define TOLK_CUBE 1
#define FW_NAME "TOLK-CUBE"
#define FW_ID "tolk"                                 // its id in ERROR-BIOS's list (public/cube/bios/catalog.json)
#define CUBE_VERSION "1.1"
#define FW_INFO_PATH "/tolk/flash/firmware.json"      // newest TOLK-CUBE: {ver, path, size, md5, notes}
#define TOLK_DATA_PATH "/tolk/data/"                  // the dictionary on error.blue (manifest.json + its files)
#define TOLK_DIR "/sd/TOLK"                           // ... and on the SD card (A:\TOLK)
