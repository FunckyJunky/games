// MP3.EXE: the cover picture of the song that plays (the JPEG in its ID3 tag), made small and grey for the views.
// A task of its own (core 0, under the card task) reads it from the card and decodes it with the JPEG decoder in the
// chip's ROM (tjpgd, scaled 1/2 .. 1/8 while decoding), crops it square, shrinks it to ART_N x ART_N and stretches
// its levels. PNG and progressive JPEGs: no cover.
#pragma once
#include <stdint.h>

namespace art {

static const int ART_N = 96;

void begin();
// the loop asks for the cover of this song (its `changes`, index and the APIC place from player::Now)
void want(uint32_t changes, int index, uint32_t off, uint32_t len, uint8_t type);
// the newest cover: grey ART_N x ART_N (0 dark .. 255 light) of song `changes`; false = none (yet)
bool get(uint32_t changes, const uint8_t*& px);

}  // namespace art
