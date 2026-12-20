#!/usr/bin/env bash
# Syntax-check all PS2 EE sources with PS2SDK headers.
# Not a compile/link or ELF validation; catches header/API and C syntax errors.
set -u
ROOT="${1:-$(pwd)}"
SDK="${PS2SDK_SRC:-/opt/ps2sdk}"
cd "$ROOT" || exit 1

INC="-I. -Isrc -Isrc/app -Isrc/common -Isrc/controller -Isrc/graphics -Isrc/localization -Isrc/storage"
INC="$INC -I$SDK/common/include"
INC="$INC -I$SDK/ee/kernel/include -I$SDK/ee/rpc/pad/include"
INC="$INC -I$SDK/ee/rpc/memorycard/include -I$SDK/ee/rpc/hdd/include"
INC="$INC -I$SDK/ee/rpc/filexio/include -I$SDK/ee/draw/include"
INC="$INC -I$SDK/ee/graph/include -I$SDK/ee/packet/include -I$SDK/ee/packet2/include -I$SDK/ee/dma/include"
INC="$INC -I$SDK/ee/math3d/include -I$SDK/ee/rpc/poweroff/include"
INC="$INC -I$SDK/ee/font/include -I$SDK/ee/libcglue/include"

fail=0
for f in $(find src -name '*.c' | sort); do
  gcc -std=gnu11 -fsyntax-only -D_EE -D__PS2__ -DPS2 -DNEWLIB_PORT_AWARE \
      $INC "$f" >/tmp/ps2_syntax_out 2>&1
  if grep -q 'error:' /tmp/ps2_syntax_out; then
    echo "FAIL $f"
    grep 'error:' -A2 -B2 /tmp/ps2_syntax_out | head -40
    fail=1
  else
    echo "OK $f"
  fi
done
exit $fail
