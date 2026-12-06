# gles2n64 / FZ: KI Gold comparison experiment

Based on ReARMed `frameskip-modern` at 14b3933 and FZ `fz-master` at
f3c381bcc58e4adce897aba323193d3f407e30e3. No gameplay validation yet.

## Verified source differences

- FZ `RSP.cpp` refreshes both VI dimensions and OpenGL scale before every
  display list. ReARMed refreshed dimensions there, but refreshed scale only
  at VI origin changes. The branch fixes scale refresh and invalidates the
  viewport/scissor when scale changes, independently of the experiment.
- FZ derives visible width from H_START and X_SCALE rather than VI_WIDTH
  (framebuffer stride), and falls back to 320x240 for zero dimensions.
- FZ `RDP.cpp` raw triangle handlers are logging-only stubs. ReARMed draws
  them. Omitting them may explain missing scenery in FZ, but neither that
  explanation nor a cause for KI's black screen is confirmed by runtime data.

## Test

Select gles2n64. Disable native and core frameskip for the initial comparison.
Restart the game after each change to **KI Gold FZ compatibility (experimental)**
(`parallel-n64-gln64-kigold-fz`):

| Value | Purpose |
| --- | --- |
| disabled | Baseline with scale refresh fix only |
| vi | FZ visible VI size only |
| raw | Omit raw RDP triangles only |
| vi-and-raw | Both changes |

The optional paths require the internal ROM title `Killer Instinct Gold`.
Other games and other video plugins do not use these paths. Raw omission is
broader than the existing Glide64 sky option: it can remove any raw triangle,
including useful geometry. HLE triangles, textured rectangles, state commands,
command lengths and interrupt handling remain on their existing paths.

Record title/menu text, attract mode, selection screen and an actual fight.
Compare the same ROM, resolution and RSP plugin; then repeat with frameskip.
The startup log prints `[GLN64-FZ-KI]` with active mode bits. A successful build
or passing unit checks does not establish that KI boots or renders correctly.

## Source references

- https://github.com/fzurita/mupen64plus-ae/blob/f3c381bcc58e4adce897aba323193d3f407e30e3/mupen64plus-video-gln64/src/RSP.cpp
- https://github.com/fzurita/mupen64plus-ae/blob/f3c381bcc58e4adce897aba323193d3f407e30e3/mupen64plus-video-gln64/src/VI.cpp
- https://github.com/fzurita/mupen64plus-ae/blob/f3c381bcc58e4adce897aba323193d3f407e30e3/mupen64plus-video-gln64/src/RDP.cpp
