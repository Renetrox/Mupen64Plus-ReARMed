#ifndef GLN64_TEXTURE_LOOKUP_H
#define GLN64_TEXTURE_LOOKUP_H

#include <string.h>
#include "Textures.h"

/* A hint, never the authority. The LRU and full texture comparison remain
 * authoritative. Each slot represents only the most recently activated
 * texture for its CRC; collisions fall back to the original LRU scan. */
#define GLN64_LOOKUP_SLOTS 256
typedef struct
{
   CachedTexture *entries[GLN64_LOOKUP_SLOTS];
} Gln64TextureLookup;

static inline void gln64_lookup_reset(Gln64TextureLookup *lookup)
{
   memset(lookup, 0, sizeof(*lookup));
}

static inline unsigned gln64_lookup_slot(uint32_t crc)
{
   return (crc ^ (crc >> 16)) & (GLN64_LOOKUP_SLOTS - 1);
}

static inline void gln64_lookup_touch(Gln64TextureLookup *lookup, CachedTexture *texture)
{
   lookup->entries[gln64_lookup_slot(texture->crc)] = texture;
}

static inline CachedTexture *gln64_lookup_find(Gln64TextureLookup *lookup, uint32_t crc)
{
   CachedTexture *texture = lookup->entries[gln64_lookup_slot(crc)];
   return texture && texture->crc == crc ? texture : NULL;
}

#endif
