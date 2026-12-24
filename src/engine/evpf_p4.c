/* evpf_p4.c - prefetched world traces for the client (p4, round 5): see evpf_p4.h.
 * Exactness: an entry is used only when the six coordinates of the segment and every context word are bit-identical
 * to those the entry was computed from, and the trace function is a pure function of them and of state that does not
 * change between EVPF_Fill and the lookups (the map's hulls; the caller puts everything else into the context).
 * Threads: EVPF_Fill writes the inputs, then plat_jobs_for runs fn on disjoint items (each item writes only its own
 * output) and returns when all are done; lookups happen afterwards on the calling thread. */
#include "evpf_p4.h"
#include "plat_jobs.h"
typedef struct { unsigned in[6]; unsigned out[EVPF_OUT / 4]; int next; } evpf_item_t;
static evpf_item_t s_items[EVPF_MAX];
static int s_n, s_head[256];
static unsigned s_ctx[EVPF_CTX], s_extra[EVPF_CTX];
static int s_nctx, s_nextra;
static evpf_trace_fn s_fn;
unsigned g_evpfHits, g_evpfMisses;
static inline unsigned Hash(const unsigned *k)
{
    unsigned h = 2166136261u;
    for (int i = 0; i < 6; i++) h = (h ^ k[i]) * 16777619u;
    return (h ^ (h >> 16)) & 255;
}
static void Job(void *ctx, int begin, int end)
{
    (void)ctx;
    for (int i = begin; i < end; i++) s_fn((const float *)s_items[i].in, (const float *)(s_items[i].in + 3), s_items[i].out);
}
void EVPF_Clear(void) { s_n = 0; s_nctx = -1; }
int EVPF_Ready(void) { return s_n > 0; }
void EVPF_Fill(int n, const float (*starts)[3], const float (*ends)[3], const unsigned *ctx, int nctx, const unsigned *extra, int nextra, evpf_trace_fn fn)
{
    if (n > EVPF_MAX) n = EVPF_MAX;
    if (nctx > EVPF_CTX || nextra > EVPF_CTX) { s_n = 0; s_nctx = -1; return; }
    for (int i = 0; i < nextra; i++) s_extra[i] = extra[i];
    s_nextra = nextra;
    for (int i = 0; i < 256; i++) s_head[i] = -1;
    for (int i = 0; i < n; i++) {
        const unsigned *a = (const unsigned *)starts[i], *b = (const unsigned *)ends[i];
        evpf_item_t *it = &s_items[i];
        it->in[0] = a[0]; it->in[1] = a[1]; it->in[2] = a[2]; it->in[3] = b[0]; it->in[4] = b[1]; it->in[5] = b[2];
        unsigned h = Hash(it->in);
        it->next = s_head[h]; s_head[h] = i;
    }
    for (int i = 0; i < nctx; i++) s_ctx[i] = ctx[i];
    s_nctx = nctx; s_fn = fn; s_n = n;
#ifdef PLATFORM_VITA
    plat_jobs_for(n, Job, 0);
#else
    Job(0, 0, n);
#endif
}
int EVPF_Lookup(const float *start, const float *end, const unsigned *ctx, int nctx, const unsigned *extra, int nextra, void *out)
{
    if (!s_n || nctx != s_nctx || nextra != s_nextra) return 0;
    const unsigned *a = (const unsigned *)start, *b = (const unsigned *)end;
    unsigned k[6] = { a[0], a[1], a[2], b[0], b[1], b[2] };
    for (int i = s_head[Hash(k)]; i >= 0; i = s_items[i].next) {
        const unsigned *in = s_items[i].in;
        if (in[0] == k[0] && in[1] == k[1] && in[2] == k[2] && in[3] == k[3] && in[4] == k[4] && in[5] == k[5]) {
            for (int j = 0; j < nctx; j++) if (ctx[j] != s_ctx[j]) { g_evpfMisses++; return 0; }
            for (int j = 0; j < s_nextra; j++) if (extra[j] != s_extra[j]) { g_evpfMisses++; return 0; }
            const unsigned *o = (const unsigned *)s_items[i].out; unsigned *d = out;
            for (int j = 0; j < EVPF_OUT / 4; j++) d[j] = o[j];
            g_evpfHits++;
            return 1;
        }
    }
    g_evpfMisses++;
    return 0;
}
