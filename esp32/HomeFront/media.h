// C6 board (no PSRAM): photos, GIFs and text pictures are kept in the flash instead, in fixed regions after the
// partitions (the firmware is built for 16 MB; the partition table "min_spiffs" ends at 4 MB). Each region is
// mapped into memory, so a JPEG or a text picture there is read like any buffer.
//   PHOTO0 / PHOTO1  1 MB each: the photo / GIF (HFP1 / HFA1 as it came). The shown one and the next one.
//   TEXTIN           1 MB: the text picture as it came (HFT1)
//   PX0 / PX1        1.6 MB each: a big text picture unpacked (1 byte per pixel): the shown one and the next one
#pragma once
#include <Arduino.h>

enum { R_PHOTO0, R_PHOTO1, R_TEXTIN, R_PX0, R_PX1, R_N };

bool mediaBegin();                 // map the regions; false = no room (then pictures are skipped)
bool mediaOk();
const uint8_t* regPtr(int r);
size_t regSize(int r);

// write a region from the start, in pieces; it erases 64 KB at a time just before writing there
struct RegWriter { int r = -1; size_t pos = 0, erased = 0; bool ok = false; };
bool regOpen(RegWriter& w, int r);
bool regWrite(RegWriter& w, const void* d, size_t n);   // false = no room / flash error (then it stays !ok)
void regClose(RegWriter& w);                            // done: what was written can be read at regPtr()
