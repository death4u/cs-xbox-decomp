/* w14_test.c: test helpers of agent w14 */
#ifdef DECOMP_TEST
/* w14_dtramp: call the function at [0x0C00F91C] with this call's arguments and registers, store its st0 result as
 * 80 bits at 0x0C00F920. */
__asm__(".globl w14_dtramp\nw14_dtramp:\n popl 0x0C00F918\n call *0x0C00F91C\n fstpt 0x0C00F920\n pushl 0x0C00F918\n ret\n");
#endif
