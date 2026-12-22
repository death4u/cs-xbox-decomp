#!/usr/bin/env python3
"""dis.py ADDR [N]: capstone disassembly of the image (intel syntax), N instructions (default up to the first ret)."""
import sys, capstone
d = open('ref/cs_image.bin', 'rb').read(); B = 0xFFF8
a = int(sys.argv[1], 16); n = int(sys.argv[2]) if len(sys.argv) > 2 else 400
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
for k, i in enumerate(md.disasm(d[a - B:a - B + 8192], a)):
    print('%06X  %-7s %s' % (i.address, i.mnemonic, i.op_str))
    if k + 1 >= n or (len(sys.argv) <= 2 and i.mnemonic.startswith('ret')): break
