// log_config.h: LOG-CUBE's name, version and update address (core/config.h includes this when it's there).
// LOG-CUBE is built from ERROR-CUBE's files (symlinked), but it only has its own screens (src/log): the cube is a
// piece of wood for the LED matrix's fireplace. Loaded by ERROR-BIOS like the other cube firmwares.
#pragma once
#define LOG_CUBE 1
#define FW_NAME "LOG-CUBE"
#define FW_ID "log"                                  // its id in ERROR-BIOS's list (public/cube/bios/catalog.json)
#define CUBE_VERSION "1.0"
#define FW_INFO_PATH "/log/flash/firmware.json"       // newest LOG-CUBE: {ver, path, size, md5, notes}
