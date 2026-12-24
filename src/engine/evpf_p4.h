/* evpf_p4.h - prefetched world traces for the client (p4, round 5; docs/cpu_p4.md "Round 5").
 * A table of (start, end) segments whose results a trace function computes ahead, on the job workers when the
 * platform has them, then looked up by exact input. The table belongs to one "context" (the words that, with the
 * segment, decide the result: here the world physent, the hull, the flags); a lookup with another context misses. */
#ifndef EVPF_P4_H
#define EVPF_P4_H
#define EVPF_MAX 1024
#define EVPF_OUT 0x44                 /* a pmtrace_t */
#define EVPF_CTX 64                   /* context words */
typedef void (*evpf_trace_fn)(const float *start, const float *end, void *out);
/* fill the table: n segments, the context, the function (run in parallel; it must only read shared state) */
void EVPF_Fill(int n, const float (*starts)[3], const float (*ends)[3], const unsigned *ctx, int nctx, const unsigned *extra, int nextra, evpf_trace_fn fn);
/* 1 and the result in out when the segment and the context match an entry */
int EVPF_Lookup(const float *start, const float *end, const unsigned *ctx, int nctx, const unsigned *extra, int nextra, void *out);
/* (extra: more context words compared where they are, e.g. a structure in memory) */
void EVPF_Clear(void);
int EVPF_Ready(void);                 /* a table is there (lookups can hit) */
extern unsigned g_evpfHits, g_evpfMisses;
#endif
