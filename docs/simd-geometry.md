# Experimental gles2n64 SIMD geometry

This opt-in experiment applies the scalar/SIMD comparison strategy from melonDS-ReARMed to gles2n64. It does not use DS pixel or depth rules. No change to other plugins, the dynarec, the RSP, frame skipping or textures is intended.

In RetroArch select gles2n64 (glN64), then its **Experimental SIMD Geometry** option. Disabled is the default. AArch64 NEON and x86-64 SSE2 accelerate matrix multiplication and the four output coordinates of vertex transforms. Other architectures retain scalar behavior. The existing implicit input w=1 and reverse accumulation order of the fourth matrix column are preserved in the source. The production build uses -Ofast, so bit-for-bit floating point equivalence is not promised under release flags; clipping and lighting regressions must be checked in games.

Run the strict and release arithmetic tests using the commands in .github/workflows/test-simd-geometry.yml. They are synthetic finite-input checks, not a game compatibility or speed benchmark. Compare the same scene with frameskip off and unchanged resolution, renderer, CPU mode and audio settings, then measure frame time/CPU use (e.g. perf stat, perf record) and check geometry, clipping, HUD and depth. Suggested games: Mario 64, GoldenEye, Conker, S.C.A.R.S., Killer Instinct Gold. Existing renderer bugs are not addressed by this patch. Do not enable by default without ARM64 and older x86-64 game tests.

Next: profile texture conversion and geometry; only extend the SIMD paths when the measured bottleneck warrants it.
