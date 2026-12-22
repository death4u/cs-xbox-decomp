#!/bin/sh
# ghidra_import.sh: import ref/cs_image.bin (raw, base 0xFFF8, x86 32-bit, MSVC) into ghidra/proj, analyse it
G=/home/claude/tools/ghidra_12.1.4_PUBLIC
cd "$(dirname "$0")/.."
MAXMEM=5G $G/support/analyzeHeadless ghidra/proj cs -import ref/cs_image.bin -loader BinaryLoader -loader-baseAddr 0xFFF8 \
  -processor x86:LE:32:default -cspec windows -analysisTimeoutPerFile 7200 -max-cpu 2 "$@"
