# Experimental Dento-inspired dynarec phase 1 (TEST)

Base: `frameskip-modern` (14b3933bd131f098e124426d7a6bc7593a0e4aab).
Reference: [beebono/mupen64plus-core-dento, bbf52dd](https://github.com/beebono/mupen64plus-core-dento/commit/bbf52dd9b23a525d6bdc69339c1ae96335db0646).

This intentionally ports only two compiler-side ideas: membership masks for
Pass 4 register-liveness lookups and caching the number of free registers
within an immutable Pass 5 scan. The Pass 4 dependency-hoisting remainder,
conditional linking, TLB/dirty-block caching and timing changes are excluded.
There is no renderer or libretro API change.

Differences from Dento: uses `IS_REG_EXCLUDED` (including Apple x18), isolates
the helpers into a host-tested header, checks generation wraparound and
keeps a compile-time baseline (`-DREARMED_DENTO_REGMAP_OPT=0`). An optional
`-DREARMED_DENTO_REGMAP_VERIFY` debug build asserts equality against the
original lookups while recompiling real ROMs (asserts must be enabled).

## Host-only tests

```sh
set -e
for mode in '29 29 -1' '29 29 18' '13 11 -1' '8 4 -1'; do
  set -- $mode
  cc -std=c99 -O2 -Wall -Wextra -Werror -fsanitize=undefined \
    -DHOST_REGS="$1" -DEXCLUDE_REG="$2" -DEXTRA_EXCLUDED="$3" \
    tests/dynarec_regmap_lookup.c -o /tmp/dynarec-regmap-lookup-test
  /tmp/dynarec-regmap-lookup-test
done
```

The host test compares the actual helper against the original linear
reference for Linux ARM64, Apple ARM64, ARM32 and x86 register layouts.
It also checks generation rollover. It does not execute guest instructions,
test the ARM64 binary ABI or measure in-game performance.

## Integration validation

Build the unmodified base and the experimental branch with the same
toolchain, options and renderer; compare timing and correctness in
GoldenEye, Conker, Killer Instinct Gold, SCARS, F-Zero X and MK4. Use the
same ROM hashes, saved game progress, scene, input, resolution and
frameskip mode. Test startup, savestates, reset, return to frontend,
and audio. Measure repeated cold runs and steady-state performance
separately. Look at frame gaps rather than only frontend FPS.
No quantified speedup is claimed without controlled A/B measurements.

## Test status — 2026-12-28

- Host differential tests: 51,200,000 membership checks and 4,000,004
  cache checks across four register layouts; passed with UBSan and ASan.
- Native x86_64 build and user gameplay test on a Pentium Dual-Core T4500
  / Intel GM45 Linux PC, using RetroArch and the phase-1 core (`84c220f`):
  the maintainer reported noticeably improved fluidity during the gameplay
  tests, including S.C.A.R.S. This is qualitative feedback, not a measured
  FPS improvement.
- The initial Conker test with gln64 showed severe graphics corruption.
  Renderer selection initially reverted to gln64 due to RetroArch's options
  handling. Subsequent testing used an isolated Glide64 options file.
  The gln64 incident has not been traced to the baseline or this patch;
  it is not recorded as resolved.
- Orange Pi 4A / native Linux ARM64 performance, full renderer coverage and
  controlled A/B measurements remain pending.
- Phase 2 ARM64 conditional linking remains separate on
  `test/dento-arm64-conditional-linking` and is not part of this integration.

The phase-1 patch is promoted to the default branch as TEST after the PC
feedback. Its compile-time baseline and verification switches remain available.

