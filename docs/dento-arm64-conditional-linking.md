# Experimental ARM64 conditional block linking (phase 2)

Base: `test/dento-dynarec-optimizations` (84c220fba028672c072782dd0595ce51d3d29009).
Reference: [beebono/mupen64plus-core-dento, b5b76928](https://github.com/beebono/mupen64plus-core-dento/commit/b5b76928ff3b4c8931f40eea1579244db40188ab).

Port only the conditional-exit idea: a B.cond instruction continues to point
to a local stub; when first resolved at runtime, the stub's leading NOP is
replaced with an unconditional B to the target. On invalidation or expiration,
restore the NOP. No hash-table shadow, TLB or CPU timing changes. Unconditional
stubs and compile-time linking retain their original layout and behavior.
Immediate instruction-cache maintenance of the writable/executable code aliases
is retained from ReARMed; the Dento deferred cache clear is not imported.

Default-on only for non-Android Linux ARM64. Other architectures and OSes
retain their existing linker. Use `-DREARMED_DENTO_ARM64_COND_LINK=0` for an
A/B build. The phase-1 register optimizations remain enabled.

## Host unit test

```sh
cc -std=c99 -O2 -Wall -Wextra -Werror -fsanitize=undefined \
  tests/dynarec_arm64_cond_link.c -o /tmp/dynarec-arm64-cond-link-test
/tmp/dynarec-arm64-cond-link-test
```

This checks branch/ADR encoding, positive/negative offsets, boundaries,
invalid targets, stub identification, repeated unlink and relink. It does
not execute machine code or verify I-cache coherency on real ARM64 silicon.

## Hardware acceptance

On Orange Pi 4A, compare against phase 1 using the same compiler, rendering
plugin, options, resolution and ROM. First check boot, gameplay, savestate
load, soft reset and core exit. Use Conker (many TLB writes), Killer Instinct
Gold, F-Zero X, SCARS and GoldenEye. Observe audio and frame gaps. No performance
claim or merge until the ARM64 build and target hardware pass.
