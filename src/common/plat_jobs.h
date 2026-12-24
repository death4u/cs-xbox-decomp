#ifndef PLAT_JOBS_H
#define PLAT_JOBS_H
/* plat_jobs.h - the job system of the Vita build (src/platform/vita/jobs.c, docs/jobs.md).
 * Two worker threads, one on core 1 and one on core 2, sleep on a semaphore. plat_jobs_for(n, fn, ctx) splits the
 * index range [0, n) into chunks, and the workers and the calling thread take chunks until none are left. It returns
 * when every item is done, so the job is submitted and joined within one call, and the frame stays serial around it.
 * fn(ctx, begin, end) must only write state of its own items, so the result does not depend on which thread ran
 * which chunk.
 * Two submitters, each with its own job slot: the main thread (core 0; both workers help) and the server thread
 * (sv_frame on core 1, registered by plat_svt.c; only the core-2 worker is woken for it). A call from any other
 * thread, a nested call, a call with jobs off (csx.cfg jobs=0) or n < 8 runs fn(ctx, 0, n) right there, serially.
 * The game C carries the calls only inside #ifdef PLATFORM_VITA, so the test build never sees them. */
typedef void (*plat_job_fn)(void *ctx, int begin, int end);
#ifdef PLATFORM_VITA
void plat_jobs_for(int n, plat_job_fn fn, void *ctx);
void plat_jobs_register(int slot);            /* the calling thread submits in slot 0 (main thread) or 1 (server thread) */
extern int g_plat_jobs_enabled;               /* csx.cfg jobs=0 turns the workers off */
#endif
#endif
