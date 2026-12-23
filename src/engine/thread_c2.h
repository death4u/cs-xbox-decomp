/* thread_c2.h - a worker thread with a queue of jobs.  Nothing in the Xbox build uses it: the thread only empties the queue */
#ifndef THREAD_C2_H
#define THREAD_C2_H
#include "../platform/xapi/xapi.h"
typedef unsigned char byte;
#define MAX_THREAD_ITEMS 11
typedef struct { void *function, *data, *context; } threaditem_t;
typedef struct {
    void **vtbl;                              /* destructor, Init, Shutdown, AddThreadItem */
    HANDLE m_hEvent;                          /* +04: there are items */
    CRITICAL_SECTION m_lock;                  /* +08 */
    volatile byte m_bRunning, m_bExited;      /* +24 */
    int m_nItems, m_nActiveItems;             /* +28 */
    threaditem_t m_Items[MAX_THREAD_ITEMS];   /* +30 */
    threaditem_t m_ActiveItems[MAX_THREAD_ITEMS];
    HANDLE m_hThread;                         /* +138 */
    unsigned m_dwThreadId;
} CThread;
_Static_assert(sizeof(CThread) == 0x140, "CThread");
CThread *CThread_Construct(CThread *self);
CThread *CThread_DeletingDestruct(CThread *self, int flags);
void CThread_Destruct(CThread *self);
CThread *IThread_DeletingDestruct(CThread *self, int flags);
byte CThread_Init(CThread *self);
byte CThread_Shutdown(CThread *self);
byte CThread_AddThreadItem(CThread *self, void *function, void *data, void *context);
DWORD CThread_ThreadProc(CThread *self);
#endif
