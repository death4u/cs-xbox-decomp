#ifndef XAPI_H
#define XAPI_H
/* The Xbox XAPI / Win32 calls the game makes, implemented natively for the Vita (src/platform/vita/xapi_*.c).
 * The game's copies of these (statically linked at 0x1FE800-0x240220) are not decompiled: decompiled code calls
 * these names instead (address -> name: docs/xapi_names.tsv). */
#include <stdint.h>
typedef void *HANDLE;
typedef uint32_t DWORD;
typedef int BOOL;
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define GENERIC_READ 0x80000000u
#define GENERIC_WRITE 0x40000000u
#define CREATE_NEW 1
#define CREATE_ALWAYS 2
#define OPEN_EXISTING 3
#define OPEN_ALWAYS 4
#define TRUNCATE_EXISTING 5
#define FILE_BEGIN 0
#define FILE_CURRENT 1
#define FILE_END 2
#define INVALID_FILE_ATTRIBUTES 0xFFFFFFFFu
#define FILE_ATTRIBUTE_DIRECTORY 0x10
#define FILE_ATTRIBUTE_NORMAL 0x80

/* path of an Xbox path on the Vita: D:\ -> the disc, T:\ U:\ Z:\ -> save / cache folders */
const char *xapi_path(const char *xbox_path, char *out, unsigned cap);

/* 1FF75E */ HANDLE CreateFileA(const char *name, DWORD access, DWORD share, void *sec, DWORD disposition, DWORD flags, HANDLE templ);
/* 1FED71 */ BOOL ReadFile(HANDLE h, void *buf, DWORD n, DWORD *got, void *ovl);
/* 1FEE5E */ BOOL WriteFile(HANDLE h, const void *buf, DWORD n, DWORD *put, void *ovl);
/* 1FF2F2 */ BOOL CloseHandle(HANDLE h);
DWORD SetFilePointer(HANDLE h, int32_t dist, int32_t *dist_hi, DWORD method);
DWORD GetFileSize(HANDLE h, DWORD *hi);
/* 200193 */ DWORD GetFileAttributesA(const char *name);
BOOL CreateDirectoryA(const char *name, void *sec);
BOOL DeleteFileA(const char *name);

/* 200487 */ DWORD GetTickCount(void);
/* 200AA0 */ DWORD SleepEx(DWORD ms, BOOL alertable);
void Sleep(DWORD ms);
BOOL QueryPerformanceCounter(int64_t *c);
BOOL QueryPerformanceFrequency(int64_t *f);

typedef struct { int32_t lock[8]; } CRITICAL_SECTION;   /* SceKernelLwMutexWork (32 bytes) */
void InitializeCriticalSection(CRITICAL_SECTION *cs);
void EnterCriticalSection(CRITICAL_SECTION *cs);
void LeaveCriticalSection(CRITICAL_SECTION *cs);
void DeleteCriticalSection(CRITICAL_SECTION *cs);

typedef DWORD (*LPTHREAD_START_ROUTINE)(void *);
HANDLE CreateThread(void *sec, DWORD stack, LPTHREAD_START_ROUTINE fn, void *arg, DWORD flags, DWORD *id);
HANDLE CreateEventA(void *sec, BOOL manual, BOOL initial, const char *name);
BOOL SetEvent(HANDLE e);
BOOL ResetEvent(HANDLE e);
DWORD WaitForSingleObject(HANDLE h, DWORD ms);

/* 202F3A */ void XMemFree(void *p, DWORD attrs);
void *XMemAlloc(DWORD size, DWORD attrs);
#endif
