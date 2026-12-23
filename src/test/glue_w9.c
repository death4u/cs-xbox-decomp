/* glue_w9.c: hand-written calls into original functions for the w9 tests (test image only) */
#ifdef DECOMP_TEST
/* 1B7BA0: string construction from [first, last) (ecx = first; string, last and an unused allocator on the stack,
 * callee pops 12) */
__asm__(".globl w9o_MStr_ConstructRange\nw9o_MStr_ConstructRange:\n"
        " push %ebx\n push %esi\n push %edi\n push %ebp\n"
        " pushl $0\n pushl 32(%esp)\n pushl 32(%esp)\n mov 32(%esp), %ecx\n"
        " mov $0x1B7BA0, %eax\n call *%eax\n"
        " pop %ebp\n pop %edi\n pop %esi\n pop %ebx\n ret\n");
#endif
