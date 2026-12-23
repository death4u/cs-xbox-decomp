/* w3_test.c: test-only helpers of agent w3 (see tests/w3lib.py) */
#ifdef DECOMP_TEST
/* w3_ftramp: call the function at [0x0C00F908] with this call's arguments and registers, store its st0 result at
 * 0x0C00F900. */
__asm__(".globl w3_ftramp\nw3_ftramp:\n popl 0x0C00F904\n call *0x0C00F908\n fstps 0x0C00F900\n pushl 0x0C00F904\n ret\n");
#endif
