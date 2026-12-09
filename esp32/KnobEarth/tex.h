// tex.h: the picture data EARTH.EXE draws with. It lives in its own flash partition "tex" (0x310000, see
// partitions.csv), written by the flasher at error.blue/knob together with the program; tools/make_tex.py makes it.
#pragma once
#include <stdint.h>

struct TexHeader {
  char magic[8];              // "KNOBTEX1"
  uint32_t version;           // 1
  uint32_t headerSize;        // 4096
  uint32_t ecolOff, ecolW, ecolH;   // Earth colour, uint16 panel-order 565
  uint32_t eauxOff, eauxW, eauxH;   // Earth extras, uint32: clouds | lights (bit0 water) << 8 | bumpA << 16 | bumpB << 24
  uint32_t moonOff, moonW, moonH;   // Moon, uint32: colour 565 | bumpA << 16 | bumpB << 24
  float earthBumpA, earthBumpB, moonBumpA, moonBumpB;   // int8 -> slope
  uint32_t total;             // bytes, header included
};

#define TEX_MAGIC "KNOBTEX1"
#define TEX_PART_SUBTYPE 0x40
#define TEX_PART_LABEL "tex"
