/* stubs_w24.c: test stand-ins for w24's tests (transcript: w5's printf transcript) */
#ifdef DECOMP_TEST
void w5_printf_log(const char *fmt, ...);
static unsigned w24_hash(const char *s) { unsigned h = 2166136261u; while (*s) h = (h ^ (unsigned char)*s++) * 16777619u; return h; }
/* MD5_Hash_File (041C70, edx = filename): digest = a hash of the name */
__asm__(".globl w24_md5\nw24_md5:\n push %edx\n call w24_md5_c\n add $4, %esp\n ret\n");
int w24_md5_c(const char *name, int ret, unsigned char *digest, int a, int b)
{
    unsigned h = w24_hash(name);
    w5_printf_log("M%s,%d,%d|", name, a, b);
    for (int i = 0; i < 16; i++) digest[i] = (unsigned char)(h >> (i % 4 * 8)) + i;
    return 1;
}
/* R_GetStudioBounds (092880, ecx = filename): 0 for names containing 'q' */
__asm__(".globl w24_bounds\nw24_bounds:\n push %ecx\n call w24_bounds_c\n add $4, %esp\n ret\n");
int w24_bounds_c(const char *name, int ret, unsigned char *mins, unsigned char *maxs)
{
    unsigned h = w24_hash(name);
    w5_printf_log("B%s|", name);
    for (const char *p = name; *p; p++) if (*p == 'q') return 0;
    for (int i = 0; i < 12; i++) { mins[i] = (unsigned char)(h >> i); maxs[i] = (unsigned char)(h >> (i + 7)); }
    return 1;
}
#endif
#ifdef DECOMP_TEST
/* Netchan_CreateFragments_ (06A910, cdecl chan, msg): the message's name, size and bytes */
typedef struct { const char *name; int flags; unsigned char *data; int maxsize, cursize; } w24_sb_t;
void w24_frag(void *chan, w24_sb_t *msg)
{
    w5_printf_log("F%x,%s,%x,%d,%d:", (unsigned)chan, msg->name, msg->flags, msg->maxsize, msg->cursize);
    for (int i = 0; i < msg->cursize && i < 200; i++) w5_printf_log("%x.", msg->data[i]);
    w5_printf_log("|");
}
#endif
#ifdef DECOMP_TEST
/* realloc (22E1E7) for the bump allocator: a new block with the old one's bytes (old size unknown: copies n bytes) */
void *w4_test_malloc(unsigned n);
void *w24_realloc(void *p, unsigned n)
{
    unsigned char *q = w4_test_malloc(n);
    for (unsigned i = 0; p && i < n; i++) q[i] = ((unsigned char *)p)[i];
    w5_printf_log("R%x,%d|", (unsigned)p, n);
    return q;
}
#endif
#ifdef DECOMP_TEST
/* DELTA_ParseDelta (0448F0): reads 8 bits into to[0] and stores the field table's id in to[1] */
int w24o_MSG_ReadBits(int numbits);
int w24_parsedelta(unsigned char *from, unsigned char *to, unsigned fields)
{
    int v = w24o_MSG_ReadBits(8);
    to[0] = (unsigned char)v; to[1] = (unsigned char)fields; to[2] = from[0];
    w5_printf_log("P%x,%x,%x|", (unsigned)to & 0xFFFF, fields, v);
    return 0;
}
#endif
