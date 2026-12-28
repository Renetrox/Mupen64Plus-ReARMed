/* SPDX-License-Identifier: GPL-2.0-or-later
 * Register lookup optimizations inspired by beebono/mupen64plus-core-dento
 * commit bbf52dd9b23a525d6bdc69339c1ae96335db0646.
 * Keep the ReARMed-specific IS_REG_EXCLUDED predicate (including Apple x18).
 */
#ifndef M64P_DEVICE_R4300_NEW_DYNAREC_REGMAP_LOOKUP_H
#define M64P_DEVICE_R4300_NEW_DYNAREC_REGMAP_LOOKUP_H

#include <stdint.h>
#include <string.h>

/* HOST_REGS, IS_REG_EXCLUDED(hr) and MAXBLOCK are provided by the caller. */
static inline void regmap_presence(const signed char map[HOST_REGS],
                                   uint64_t bits[2])
{
  int hr;
  bits[0] = bits[1] = 0;
  for (hr = 0; hr < HOST_REGS; hr++) {
    if (!IS_REG_EXCLUDED(hr) && map[hr] >= 0) {
      unsigned r = (unsigned)map[hr];
      bits[r >> 6] |= UINT64_C(1) << (r & 63);
    }
  }
}

static inline int regmap_has(const uint64_t bits[2], int reg)
{
  unsigned r = (unsigned)reg;
  return r < 128 && ((bits[r >> 6] >> (r & 63)) & UINT64_C(1));
}

struct regmap_free_cache {
  uint32_t epoch;
  uint32_t stamp[2][MAXBLOCK];
  unsigned char count[2][MAXBLOCK];
};

/* Each scan sees stable regstats; start a new generation before the next
 * scan, even if an earlier scan did not modify any maps. Handle wraparound
 * so that a stale entry can never accidentally look current. */
static inline void regmap_free_cache_begin(struct regmap_free_cache *cache)
{
  if (++cache->epoch == 0) {
    memset(cache->stamp, 0, sizeof(cache->stamp));
    cache->epoch = 1;
  }
}

static inline int regmap_free_cache_count(struct regmap_free_cache *cache,
                                         unsigned branch, unsigned index,
                                         const signed char map[HOST_REGS])
{
  if (cache->stamp[branch][index] != cache->epoch) {
    int hr, count = 0;
    for (hr = 0; hr < HOST_REGS; hr++)
      if (!IS_REG_EXCLUDED(hr) && map[hr] < 0)
        count++;
    cache->count[branch][index] = (unsigned char)count;
    cache->stamp[branch][index] = cache->epoch;
  }
  return cache->count[branch][index];
}

#endif
