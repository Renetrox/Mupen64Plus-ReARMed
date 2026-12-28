/* SPDX-License-Identifier: GPL-2.0-or-later
 * Conditional exit stub linking inspired by beebono/mupen64plus-core-dento
 * b5b76928ff3b4c8931f40eea1579244db40188ab.
 *
 * The conditional site always targets its nearby stub. The stub begins with
 * NOP, becomes B target once linked, and returns to NOP upon invalidation.
 * Use unsigned decoding rather than left-shifting negative signed values.
 */
#ifndef M64P_DEVICE_R4300_NEW_DYNAREC_ARM64_COND_LINK_H
#define M64P_DEVICE_R4300_NEW_DYNAREC_ARM64_COND_LINK_H

#include <stdint.h>

#define ARM64_COND_STUB_NOP UINT32_C(0xd503201f)
#define ARM64_COND_STUB_WORDS 5

static inline int arm64_cond_is_site(uint32_t word)
{
  return (word & UINT32_C(0xff000010)) == UINT32_C(0x54000000);
}

static inline int arm64_cond_is_b(uint32_t word)
{
  return (word & UINT32_C(0xfc000000)) == UINT32_C(0x14000000);
}

static inline int64_t arm64_cond_sign_extend(uint32_t value, unsigned bits)
{
  return (int64_t)value -
         ((value & (UINT32_C(1) << (bits - 1))) ? (INT64_C(1) << bits) : 0);
}

static inline uintptr_t arm64_cond_site_target(uint32_t word, uintptr_t pc)
{
  return pc + (uintptr_t)(arm64_cond_sign_extend((word >> 5) & UINT32_C(0x7ffff), 19) * 4);
}

static inline uintptr_t arm64_cond_adr_target(uint32_t word, uintptr_t pc)
{
  uint32_t imm = (((word >> 5) & UINT32_C(0x7ffff)) << 2) |
                 ((word >> 29) & UINT32_C(3));
  return pc + (uintptr_t)arm64_cond_sign_extend(imm, 21);
}

/* Original, unconditional stubs start with MOVZ; only conditional stubs
 * have NOP or B as their first word. */
static inline int arm64_cond_is_stub(const uint32_t *stub)
{
  return stub[0] == ARM64_COND_STUB_NOP || arm64_cond_is_b(stub[0]);
}

static inline uintptr_t arm64_cond_stub_target(const uint32_t *stub)
{
  uintptr_t pc = (uintptr_t)stub;
  if (arm64_cond_is_b(stub[0]))
    return pc + (uintptr_t)(arm64_cond_sign_extend(stub[0] & UINT32_C(0x3ffffff), 26) * 4);
  return pc;
}

static inline int arm64_cond_stub_matches(const uint32_t *stub, uintptr_t site)
{
  /* NOP/B, MOVZ w1, MOVK w1, ADR x0, B linker. */
  return arm64_cond_is_stub(stub) &&
         (stub[1] & UINT32_C(0xffe0001f)) == UINT32_C(0x52a00001) &&
         (stub[2] & UINT32_C(0xffe0001f)) == UINT32_C(0x72800001) &&
         (stub[3] & UINT32_C(0x9f00001f)) == UINT32_C(0x10000000) &&
         arm64_cond_adr_target(stub[3], (uintptr_t)(stub + 3)) == site &&
         arm64_cond_is_b(stub[4]);
}

/* Return 0 without changing the stub if a link is unrepresentable. */
static inline int arm64_cond_stub_link(uint32_t *stub, uintptr_t target)
{
  uintptr_t pc = (uintptr_t)stub;
  int64_t offset;
  if (stub[0] != ARM64_COND_STUB_NOP || ((target | pc) & 3))
    return 0;
  if (target >= pc) {
    if (target - pc >= UINT32_C(134217728))
      return 0;
    offset = (int64_t)(target - pc);
  } else {
    if (pc - target > UINT32_C(134217728))
      return 0;
    offset = -(int64_t)(pc - target);
  }
  stub[0] = UINT32_C(0x14000000) |
            ((uint32_t)(offset / 4) & UINT32_C(0x3ffffff));
  return 1;
}

/* Return whether an instruction actually changed (and needs I-cache flush). */
static inline int arm64_cond_stub_unlink(uint32_t *stub)
{
  if (!arm64_cond_is_b(stub[0]))
    return 0;
  stub[0] = ARM64_COND_STUB_NOP;
  return 1;
}

#endif
