/* SPDX-License-Identifier: GPL-2.0-or-later
 * Host-side tests of the actual ARM64 branch encoding helpers. No guest
 * code execution; runnable on x86_64 as well as ARM64.
 */
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include "../mupen64plus-core/src/device/r4300/new_dynarec/arm64/cond_link.h"

static uint32_t code[256];

static uint32_t encode_cond(int64_t offset, unsigned cond)
{
  return UINT32_C(0x54000000) |
         (((uint32_t)(offset / 4) & UINT32_C(0x7ffff)) << 5) |
         (cond & 15);
}

static uint32_t encode_adr(int64_t offset)
{
  uint32_t imm = (uint32_t)offset & UINT32_C(0x1fffff);
  return UINT32_C(0x10000000) | ((imm & 3) << 29) |
         ((imm >> 2) << 5);
}

static uint32_t encode_b(int64_t offset)
{
  return UINT32_C(0x14000000) | ((uint32_t)(offset / 4) & UINT32_C(0x3ffffff));
}

int main(void)
{
  uint32_t *site = code+8, *stub = code+40;
  uintptr_t pc = (uintptr_t)stub;
  const uintptr_t base = UINT64_C(0x100000000);
  const int64_t cond_edges[] = {-1048576, -4, 0, 4, 1048572};
  const int64_t b_edges[] = {-134217728, -4, 0, 4, 134217724};
  const int64_t adr_edges[] = {-1048576, -1, 0, 1, 1048575};
  unsigned i, c;
  unsigned valid = 0;

  for (i=0; i<sizeof(cond_edges)/sizeof(cond_edges[0]); i++)
    for (c=0; c<16; c++) {
      uint32_t conditional = encode_cond(cond_edges[i], c);
      assert(arm64_cond_is_site(conditional));
      assert(arm64_cond_site_target(conditional, base) == base+(uintptr_t)cond_edges[i]);
      valid++;
    }
  assert(!arm64_cond_is_site(UINT32_C(0x54000010))); /* BC.cond, not B.cond */
  assert(!arm64_cond_is_site(UINT32_C(0x14000000)));
  assert(!arm64_cond_is_site(UINT32_C(0x94000000)));
  for (i=0; i<sizeof(adr_edges)/sizeof(adr_edges[0]); i++)
    assert(arm64_cond_adr_target(encode_adr(adr_edges[i]), base)==base+(uintptr_t)adr_edges[i]);

  *site = encode_cond((int64_t)((uintptr_t)stub-(uintptr_t)site), 1);
  stub[0] = ARM64_COND_STUB_NOP;
  stub[1] = UINT32_C(0x52a00001);
  stub[2] = UINT32_C(0x72800001);
  stub[3] = encode_adr((int64_t)(uintptr_t)site-(int64_t)(uintptr_t)(stub+3));
  stub[4] = encode_b(64);
  assert(arm64_cond_site_target(*site, (uintptr_t)site) == pc);
  assert(arm64_cond_stub_matches(stub, (uintptr_t)site));
  assert(!arm64_cond_stub_matches(stub, (uintptr_t)(site+1)));
  assert(arm64_cond_stub_target(stub) == pc);
  assert(!arm64_cond_stub_unlink(stub));

  for (i=0; i<sizeof(b_edges)/sizeof(b_edges[0]); i++) {
    uintptr_t target = pc+(uintptr_t)b_edges[i];
    uint32_t saved_site = *site, saved_adr = stub[3];
    assert(arm64_cond_stub_link(stub, target));
    assert(stub[0] == encode_b(b_edges[i]));
    assert(arm64_cond_stub_target(stub) == target);
    assert(arm64_cond_stub_matches(stub, (uintptr_t)site));
    assert(!arm64_cond_stub_link(stub, target)); /* already linked */
    assert(arm64_cond_stub_unlink(stub));
    assert(!arm64_cond_stub_unlink(stub)); /* repeated invalidation */
    assert(arm64_cond_stub_target(stub)==pc);
    assert(*site==saved_site && stub[3]==saved_adr);
    valid++;
  }
  assert(!arm64_cond_stub_link(stub, pc+UINT32_C(134217728)));
  assert(!arm64_cond_stub_link(stub, pc-UINT32_C(134217732)));
  assert(!arm64_cond_stub_link(stub, pc+2));
  assert(stub[0]==ARM64_COND_STUB_NOP);

  /* A backward conditional branch, forward ADR, and repeated re-linking. */
  site = code+100;
  stub = code+20;
  *site = encode_cond((int64_t)(uintptr_t)stub-(int64_t)(uintptr_t)site, 0);
  stub[0] = ARM64_COND_STUB_NOP;
  stub[1] = UINT32_C(0x52a00001);
  stub[2] = UINT32_C(0x72800001);
  stub[3] = encode_adr((int64_t)(uintptr_t)site-(int64_t)(uintptr_t)(stub+3));
  stub[4] = encode_b(64);
  assert(arm64_cond_site_target(*site, (uintptr_t)site)==(uintptr_t)stub);
  assert(arm64_cond_stub_matches(stub, (uintptr_t)site));
  for (i=0; i<100000; i++) {
    uintptr_t target = (uintptr_t)code+(uintptr_t)((i%256)*4);
    assert(arm64_cond_stub_link(stub,target));
    assert(arm64_cond_stub_target(stub)==target);
    assert(arm64_cond_stub_unlink(stub));
    assert(arm64_cond_stub_target(stub)==(uintptr_t)stub);
  }
  assert(!arm64_cond_is_stub((uint32_t[]){UINT32_C(0x52a00001)}));
  printf("ARM64 branch encoding: %u boundary/condition cases and 100000 link/unlink cycles PASS\n",valid);
  return 0;
}
