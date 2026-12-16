#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
${CC:-cc} -O1 -g -fcommon -ffunction-sections -fdata-sections \
  -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer \
  -DHAVE_OPENGL -D__LIBRETRO__ -DM64P_PLUGIN_API \
  -Ilibretro-common/include -Ilibretro -Iinclude -Imupen64plus-core/src/api \
  -Imupen64plus-core/src -Imupen64plus-core/custom \
  tests/gles2n64_fz_compat.c gles2n64/src/GBI.c gles2n64/src/gSP_gles2n64.c \
  libretro-common/encodings/encoding_crc32.c \
  -Wl,--gc-sections -lm -o "$tmp/compat"
"$tmp/compat"
