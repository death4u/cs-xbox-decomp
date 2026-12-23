/* thread_c2.c - class CThread, an unused worker thread */
#include "thread_c2.h"
#include "mathlib.h"
GLOBAL(void *, CThread_vtbl[]);          /* 33A0A8 */
GLOBAL(void *, IThread_vtbl[]);          /* 33A0B8 */
void free(void *p);
void *memcpy(void *dest, const void *src, unsigned count);
#ifdef DECOMP_TEST                       /* the test image calls through the kernel import slots (the tests put stubs there) */
GLOBAL(void, (WINAPI *c2imp_EnterCriticalSection)(CRITICAL_SECTION *cs));        /* 3210C0 */
GLOBAL(void, (WINAPI *c2imp_LeaveCriticalSection)(CRITICAL_SECTION *cs));        /* 3210C4 */
GLOBAL(void, (WINAPI *c2imp_InitializeCriticalSection)(CRITICAL_SECTION *cs));   /* 3210C8 */
#define EnterCriticalSection(cs) c2imp_EnterCriticalSection(cs)
#define LeaveCriticalSection(cs) c2imp_LeaveCriticalSection(cs)
#define InitializeCriticalSection(cs) c2imp_InitializeCriticalSection(cs)
#endif
void *CreateEvent_xb(void *security, int manualReset, int initialState, const char *name);
int SetEvent_xb(void *event);
int ResetEvent_xb(void *event);
int WaitForSingleObject_xb(void *handle, unsigned milliseconds);
int CloseHandle_xb(void *handle);
void Sleep_xb(int milliseconds);
void *CreateThread_xb(void *security, unsigned stackSize, void *start, void *parameter, unsigned flags, unsigned *threadId);

/* 0B0490: CThread_Destruct */
void CThread_Destruct(CThread *self) { self->vtbl = IThread_vtbl; }

/* 0B0420: IThread_DeletingDestruct */
CThread *IThread_DeletingDestruct(CThread *self, int flags)
{
    self->vtbl = IThread_vtbl;
    if (flags & 1) free(self);
    return self;
}

/* 0B0440: CThread_Construct */
CThread *CThread_Construct(CThread *self)
{
    self->m_bRunning = 0;
    self->vtbl = CThread_vtbl;
    self->m_hEvent = 0;
    self->m_hThread = 0;
    self->m_dwThreadId = 0;
    self->m_bExited = 0;
    return self;
}

/* 0B0460: CThread_DeletingDestruct */
CThread *CThread_DeletingDestruct(CThread *self, int flags)
{
    CThread_Destruct(self);
    if ((flags & 1) && self) free(self);
    return self;
}

/* 0B04A0: CThread_ThreadProc - takes the items over; what would run them was removed (sic) */
DWORD CThread_ThreadProc(CThread *self)
{
    while (self->m_bRunning) {
        WaitForSingleObject_xb(self->m_hEvent, 0xFFFFFFFF);
        EnterCriticalSection(&self->m_lock);
        memcpy(self->m_ActiveItems, self->m_Items, self->m_nItems * sizeof(threaditem_t));
        self->m_nActiveItems = self->m_nItems;
        self->m_nItems = 0;
        ResetEvent_xb(self->m_hEvent);
        LeaveCriticalSection(&self->m_lock);
    }
    self->m_bExited = 1;
    return 1;
}

/* 0B0520: CThread_Shutdown */
byte CThread_Shutdown(CThread *self)
{
    if (self->m_hEvent) {
        self->m_bExited = 0;
        self->m_bRunning = 0;
        SetEvent_xb(self->m_hEvent);
        while (!self->m_bExited) Sleep_xb(1);
        CloseHandle_xb(self->m_hEvent);
    }
    return 1;
}

/* 0B0560: CThread_Init */
byte CThread_Init(CThread *self)
{
    InitializeCriticalSection(&self->m_lock);
    self->m_hEvent = CreateEvent_xb(0, 1, 0, 0);
    self->m_bRunning = 1;
    self->m_hThread = CreateThread_xb(0, 0, (void *)CThread_ThreadProc, self, 0, &self->m_dwThreadId);
    return self->m_hThread != 0;
}

/* 0B05B0: CThread_AddThreadItem - false if the function is queued already or the queue is full */
byte CThread_AddThreadItem(CThread *self, void *function, void *data, void *context)
{
    byte added = 0;
    int i;
    EnterCriticalSection(&self->m_lock);
    for (i = 0; i < self->m_nItems; i++)
        if (self->m_Items[i].function == function) break;
    if (i >= self->m_nItems && self->m_nItems < MAX_THREAD_ITEMS - 1) {
        self->m_Items[self->m_nItems].function = function;
        self->m_Items[self->m_nItems].data = data;
        self->m_Items[self->m_nItems].context = context;
        self->m_nItems++;
        added = 1;
    }
    LeaveCriticalSection(&self->m_lock);
    if (added) SetEvent_xb(self->m_hEvent);
    return added;
}
