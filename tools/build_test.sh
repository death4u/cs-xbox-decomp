#!/bin/sh
# build_test.sh: the decompiled sources as one flat 32-bit x86 image at 0x10000000 for tools/difftest.py (incremental)
set -e; cd "$(dirname "$0")/.."; mkdir -p build/t
if [ -f tools/gen_c2.py ]; then python3 tools/gen_c2.py; fi
rm -f build/OK
make -s -j2 -f tools/test.mk build/decomp.elf
touch build/OK
