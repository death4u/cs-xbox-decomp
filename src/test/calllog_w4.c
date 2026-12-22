/* calllog_w4.c: stand-ins for original functions a test does not want to run (tests/w4util.py patch_log jumps the
 * original's entry to w4_log<N>).  Each call appends {N, ecx, edx, arg0..argN-1} to a log in the scratch area
 * (count at 0x0C005FFC, records from 0x0C005000; ecx/edx only when 0x0C005FF4 is set) and returns the value at 0x0C005FF8 (eax) / leaves st0 alone.
 * N is the number of stack arguments: only those can be compared (the stack above them belongs to the callers). */
#define CALLLOG_STUB(n) \
    __asm__(".globl w4_log" #n "\nw4_log" #n ":\n" \
            "  push %edi\n  push %esi\n" \
            "  mov 0x0C005FFC, %edi\n  lea 0x0C005000(%edi), %edi\n" \
            "  movl $" #n ", (%edi)\n  movl $0, 4(%edi)\n  movl $0, 8(%edi)\n  cmpl $0, 0x0C005FF4\n  je 3f\n  mov %ecx, 4(%edi)\n  mov %edx, 8(%edi)\n  3:\n" \
            "  lea 12(%esp), %esi\n  push %ecx\n  mov $" #n ", %ecx\n  add $12, %edi\n" \
            "  1: test %ecx, %ecx\n  jz 2f\n  mov (%esi), %eax\n  mov %eax, (%edi)\n  add $4, %esi\n  add $4, %edi\n  dec %ecx\n  jmp 1b\n" \
            "  2: pop %ecx\n  sub $0x0C005000, %edi\n  mov %edi, 0x0C005FFC\n" \
            "  mov 0x0C005FF8, %eax\n  pop %esi\n  pop %edi\n  ret\n");
CALLLOG_STUB(0) CALLLOG_STUB(1) CALLLOG_STUB(2) CALLLOG_STUB(3) CALLLOG_STUB(4) CALLLOG_STUB(5) CALLLOG_STUB(6)
CALLLOG_STUB(7) CALLLOG_STUB(8)
