/* glue_w1.c: weak stand-ins for utilities of the original that world_w1.c calls (common.c) */
__attribute__((weak)) int Q_strlen(const char *s) { int n = 0; while (s[n]) n++; return n; }
__attribute__((weak)) void Q_memcpy(void *d, const void *s, int n) { for (int i = 0; i < n; i++) ((char *)d)[i] = ((const char *)s)[i]; }
__attribute__((weak)) void Q_memset(void *d, int c, int n) { for (int i = 0; i < n; i++) ((char *)d)[i] = (char)c; }
/* thunks into original functions not decompiled yet (register calls), weak so a decompiled version replaces them */
struct hull_s; struct edict_s; struct trace_s;
/* 08BAE0: SV_HullForStudioModel (ecx = maxs, edx = mins, eax = offset; ent, &numhulls on the stack) */
__attribute__((weak)) struct hull_s *SV_HullForStudioModel(struct edict_s *ent, const float *mins, const float *maxs, float *offset, int *pNumHulls)
{
    struct hull_s *r; int d1, d2;
    __asm__ volatile("push %[n]\n\tpush %[e]\n\tcall *%[f]\n\tadd $8, %%esp"
        : "=a"(r), "=c"(d1), "=d"(d2) : [n]"r"(pNumHulls), [e]"r"(ent), "1"(maxs), "2"(mins), "0"(offset), [f]"r"(0x8BAE0) : "memory", "cc");
    return r;
}
/* 077530: SV_SetGlobalTrace (eax = trace) */
__attribute__((weak)) void SV_SetGlobalTrace(struct trace_s *trace)
{
    int d0, d1, d2;
    __asm__ volatile("call *%[f]" : "=a"(d0), "=c"(d1), "=d"(d2) : "0"(trace), [f]"r"(0x77530) : "memory", "cc");
}
/* 1BA870: VectorNormalize (ecx = v), returns the length in st0 */
__attribute__((weak)) float VectorNormalize(float *v)
{
    long double r; int d0, d1, d2;
    __asm__ volatile("call *%[f]" : "=t"(r), "=a"(d0), "=c"(d1), "=d"(d2) : "2"(v), [f]"r"(0x1BA870) : "memory", "cc");
    return (float)r;
}
/* 07B4D0: ED_Free (esi = ed) */
__attribute__((weak)) void ED_Free(struct edict_s *ed)
{
    int d0, d1, d2;
    __asm__ volatile("call *%[f]" : "=a"(d0), "=c"(d1), "=d"(d2) : "S"(ed), [f]"r"(0x7B4D0) : "memory", "cc");
}
/* 095CF0: SV_StartSound (ebx = recipients, esi = entity, eax = flags?, ecx = pitch; channel?, sample, volume,
 * attenuation on the stack).  Every call in sv_phys passes 0 for both the eax and the first stack argument. */
__attribute__((weak, naked)) void SV_StartSound(int recipients, struct edict_s *entity, int channel, const char *sample, int volume, float attenuation, int fFlags, int pitch)
{
    __asm__("push %ebx\n\tpush %esi\n\t"
            "mov 12(%esp), %ebx\n\tmov 16(%esp), %esi\n\tmov 36(%esp), %eax\n\tmov 40(%esp), %ecx\n\t"
            "push 32(%esp)\n\tpush 32(%esp)\n\tpush 32(%esp)\n\tpush 32(%esp)\n\t"
            "mov $0x95CF0, %edx\n\tcall *%edx\n\tadd $16, %esp\n\tpop %esi\n\tpop %ebx\n\tret");
}
