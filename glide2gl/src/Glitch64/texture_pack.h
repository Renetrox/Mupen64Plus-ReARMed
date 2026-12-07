#ifndef GLIDE64_TEXTURE_PACK_H
#define GLIDE64_TEXTURE_PACK_H

#include <stddef.h>
#include <stdint.h>

/* Same-size, independent texels let the compiler vectorize in-place. */
static inline void glide64_pack_rgb5_a1(uint16_t *texels, size_t count)
{
   size_t i;
   for (i = 0; i < count; i++)
   {
      uint16_t texel = texels[i];
      texels[i] = (uint16_t)((texel << 1) | (texel >> 15));
   }
}

#endif
