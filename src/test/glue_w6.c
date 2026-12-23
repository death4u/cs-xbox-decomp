/* glue_w6.c: hand-written calls into original functions for the w6 tests (test image only; weak, so a decompiled
 * version replaces them) */
#ifdef DECOMP_TEST
/* 0B8EF0: SV_Move (edx = end; hidden return pointer, start, mins, maxs, type, passedict, monsterClipBrush on the
 * stack, caller pops).  gcc's struct return: hidden pointer first on the stack, popped by the callee. */
__asm__(".globl w6o_SV_Move\nw6o_SV_Move:\n.weak SV_Move\n.set SV_Move, w6o_SV_Move\n\n"
        " mov 20(%esp), %edx\n"
        " pushl 32(%esp)\n pushl 32(%esp)\n pushl 32(%esp)\n"     /* monsterClipBrush, passedict, type */
        " pushl 28(%esp)\n pushl 28(%esp)\n pushl 28(%esp)\n"     /* maxs, mins, start */
        " pushl 28(%esp)\n"                                       /* hidden return pointer */
        " mov $0xB8EF0, %eax\n call *%eax\n add $28, %esp\n mov 4(%esp), %eax\n ret $4\n");
/* 0A6700: SV_Trace_Toss (ecx = ent, ebx = ignore; hidden return pointer on the stack, caller pops) */
__asm__(".globl w6o_SV_Trace_Toss\nw6o_SV_Trace_Toss:\n.weak SV_Trace_Toss\n.set SV_Trace_Toss, w6o_SV_Trace_Toss\n\n"
        " push %ebx\n mov 12(%esp), %ecx\n mov 16(%esp), %ebx\n pushl 8(%esp)\n"
        " mov $0xA6700, %eax\n call *%eax\n add $4, %esp\n pop %ebx\n mov 4(%esp), %eax\n ret $4\n");
#endif
