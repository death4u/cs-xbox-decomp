#!/bin/sh
# build_test.sh: the decompiled sources as one flat 32-bit x86 image at 0x10000000 for tools/difftest.py
set -e; cd "$(dirname "$0")/.."; mkdir -p build/t
for f in $(find src -name '*.c' ! -path 'src/platform/*'); do o=build/t/$(echo $f | tr / _).o; gcc -m32 -O2 -DXREAL_X87 -DDECOMP_TEST -fno-pic -ffreestanding -fno-builtin -fno-stack-protector $(find src -type d ! -path "src/platform*" | sed "s/^/-I/") -c $f -o $o; done
ld -m elf_i386 -N -Ttext=0x10000000 -e 0 -o build/decomp.elf build/t/*.o $(ls src/test/*.ld)
