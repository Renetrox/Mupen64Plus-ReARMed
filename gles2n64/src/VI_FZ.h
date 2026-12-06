#ifndef GLN64_VI_FZ_H
#define GLN64_VI_FZ_H

#include <stdint.h>
#include <string.h>

static inline unsigned gln64_ki_fz_mode(unsigned mode, const char *romname)
{
   return strcmp(romname, "Killer Instinct Gold") == 0 ? mode : 0;
}

/* FZ VI_UpdateSize arithmetic, with guards for invalid/blank VI registers.
 * VI_WIDTH is a memory stride; FZ obtains visible width from H_START/X_SCALE.
 * Keep zero-sized or reversed windows away from division and unsigned wrap. */
static inline void gln64_fz_vi_size(uint32_t stride, uint32_t xreg,
      uint32_t yreg, uint32_t hreg, uint32_t vreg,
      uint32_t *width, uint32_t *height)
{
   const float xs = (xreg & 0xfff) / 1024.0f;
   const float ys = (yreg & 0xfff) / 1024.0f;
   const uint32_t hs = (hreg >> 16) & 0x3ff;
   uint32_t he = hreg & 0x3ff;
   const uint32_t vs = (vreg >> 17) & 0x1ff;
   const uint32_t ve = (vreg >> 1) & 0x1ff;
   if (he == hs && xs > 0.0f)
      he = (uint32_t)(stride / xs);
   *width = he > hs ? (uint32_t)((he - hs) * xs) : 0;
   *height = ve > vs ? (uint32_t)((ve - vs) * ys * 1.0126582f) : 0;
   if (*width == 0) *width = 320;
   if (*height == 0) *height = 240;
}
#endif
