// Big buffers: in PSRAM on the S3 board; the C6 board has none, so there in its internal memory.
#pragma once
#include <Arduino.h>
#include "config.h"
#if HF_C6
static inline void* hfMalloc(size_t n) { return malloc(n); }
static inline void* hfRealloc(void* p, size_t n) { return realloc(p, n); }
#else
static inline void* hfMalloc(size_t n) { return ps_malloc(n); }
static inline void* hfRealloc(void* p, size_t n) { return ps_realloc(p, n); }
#endif
