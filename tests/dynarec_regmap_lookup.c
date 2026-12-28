/* SPDX-License-Identifier: GPL-2.0-or-later
 * Host-side differential test of the actual ReARMed helper. Compile with
 * one of the four HOST_REGS / excluded-register layouts in the audit doc.
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#ifndef HOST_REGS
#define HOST_REGS 29
#endif
#ifndef EXCLUDE_REG
#define EXCLUDE_REG 29
#endif
#ifndef EXTRA_EXCLUDED
#define EXTRA_EXCLUDED (-1)
#endif
#define IS_REG_EXCLUDED(hr) ((hr)==EXCLUDE_REG || (hr)==EXTRA_EXCLUDED)
#define MAXBLOCK 4096
#include "../mupen64plus-core/src/device/r4300/new_dynarec/regmap_lookup.h"

static uint32_t rng = UINT32_C(0x4d658892);
static uint32_t random_word(void)
{
  rng ^= rng << 13;
  rng ^= rng >> 17;
  rng ^= rng << 5;
  return rng;
}

static void random_map(signed char map[HOST_REGS])
{
  int i;
  for (i = 0; i < HOST_REGS; i++)
    map[i] = (signed char)((int)(random_word() & 255) - 128);
}

/* Reference implementation matching get_reg and count_free_regs in ReARMed. */
static int ref_has(const signed char map[HOST_REGS], int r)
{
  int hr;
  for (hr = 0; hr < HOST_REGS; hr++)
    if (!IS_REG_EXCLUDED(hr) && map[hr] == r)
      return 1;
  return 0;
}

static int ref_free(const signed char map[HOST_REGS])
{
  int hr, count = 0;
  for (hr = 0; hr < HOST_REGS; hr++)
    if (!IS_REG_EXCLUDED(hr) && map[hr] < 0)
      count++;
  return count;
}

static struct regmap_free_cache cache;

int main(void)
{
  signed char map[HOST_REGS], pre[HOST_REGS], branch[HOST_REGS];
  unsigned n;
  uint64_t present_checks = 0, cache_checks = 0;

  for (n = 0; n < 100000; n++) {
    uint64_t bits[2], before, after;
    unsigned index = random_word() % MAXBLOCK;
    int r, hr;
    random_map(map);
    random_map(pre);
    random_map(branch);
    regmap_presence(map, bits);
    for (r = 0; r < 128; r++) {
      assert(regmap_has(bits, r) == ref_has(map, r));
      present_checks++;
    }
    assert(!regmap_has(bits, -1));
    assert(!regmap_has(bits, 128));
    before = after = (UINT64_C(1) << HOST_REGS) - 1;
    for (hr = 0; hr < HOST_REGS; hr++) {
      if (pre[hr] >= 0 && !ref_has(map, pre[hr]))
        before &= ~(UINT64_C(1) << hr);
      if (pre[hr] >= 0 && !regmap_has(bits, pre[hr]))
        after &= ~(UINT64_C(1) << hr);
    }
    assert(before == after);
    regmap_free_cache_begin(&cache);
    for (r = 0; r < 4; r++) {
      assert(regmap_free_cache_count(&cache, 0, index, map) == ref_free(map));
      assert(regmap_free_cache_count(&cache, 1, index, branch) == ref_free(branch));
      cache_checks += 2;
    }
    /* Same index, changed maps, new scan: cached answers must be invalid. */
    random_map(map);
    random_map(branch);
    regmap_free_cache_begin(&cache);
    assert(regmap_free_cache_count(&cache, 0, index, map) == ref_free(map));
    assert(regmap_free_cache_count(&cache, 1, index, branch) == ref_free(branch));
    cache_checks += 2;
  }

  /* Cache generation overflow: generation 1 may already be in the table. */
  cache.epoch = UINT32_MAX;
  cache.stamp[0][MAXBLOCK - 1] = 1;
  cache.count[0][MAXBLOCK - 1] = 255;
  memset(map, -1, sizeof(map));
  regmap_free_cache_begin(&cache);
  assert(cache.epoch == 1);
  assert(regmap_free_cache_count(&cache, 0, MAXBLOCK - 1, map) == ref_free(map));
  cache_checks++;

  printf("HOST_REGS=%d excluded=%d extra=%d: %llu membership and %llu cache checks; PASS\n",
         HOST_REGS, EXCLUDE_REG, EXTRA_EXCLUDED,
         (unsigned long long)present_checks, (unsigned long long)cache_checks);
  return 0;
}
