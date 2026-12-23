#ifndef XAPI_H
#define XAPI_H
/* The Xbox XAPI / Win32 calls the game makes, implemented natively for the Vita (src/platform/vita/xapi_*.c).
 * The game's copies of these (statically linked at 0x1FE800-0x240220) are not decompiled: decompiled code calls
 * these names instead (address -> name: docs/xapi_names.tsv). */
#include <stdint.h>
#ifdef DECOMP_TEST
#define WINAPI __attribute__((stdcall))   /* the test image calls the originals */
#else
#define WINAPI
#endif
typedef void *HANDLE;
typedef uint32_t DWORD;
typedef int BOOL;
/* Win32 / XAPI calls are stdcall on the Xbox: in the test image (which calls the originals) the attribute matters */
#ifdef DECOMP_TEST
#define WINAPI __attribute__((stdcall))
#else
#define WINAPI
#endif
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

/* 1FE8E5 */ HANDLE WINAPI CreateFileA(const char *name, DWORD access, DWORD share, void *sec, DWORD disposition, DWORD flags, HANDLE templ);
/* 1FED71 */ BOOL WINAPI ReadFile(HANDLE h, void *buf, DWORD n, DWORD *got, void *ovl);
/* 1FEE5E */ BOOL WINAPI WriteFile(HANDLE h, const void *buf, DWORD n, DWORD *put, void *ovl);
/* 1FF2F2 */ BOOL WINAPI CloseHandle(HANDLE h);
DWORD WINAPI SetFilePointer(HANDLE h, int32_t dist, int32_t *dist_hi, DWORD method);
/* 1FF2B7 */ DWORD WINAPI GetFileSize(HANDLE h, DWORD *hi);
/* 200193 */ DWORD WINAPI GetFileAttributesA(const char *name);
BOOL WINAPI CreateDirectoryA(const char *name, void *sec);
BOOL WINAPI DeleteFileA(const char *name);

/* 200487 */ DWORD WINAPI GetTickCount(void);
/* 200AA0 */ DWORD WINAPI SleepEx(DWORD ms, BOOL alertable);
/* 200B04 */ void WINAPI Sleep(DWORD ms);
BOOL WINAPI QueryPerformanceCounter(int64_t *c);
/* 200E3D */ BOOL WINAPI QueryPerformanceFrequency(int64_t *f);

typedef struct { int32_t w[7]; } CRITICAL_SECTION;   /* the Xbox's 0x1C bytes; the Vita keeps a pointer to its mutex in w[0] */
void WINAPI InitializeCriticalSection(CRITICAL_SECTION *cs);
void WINAPI EnterCriticalSection(CRITICAL_SECTION *cs);
void WINAPI LeaveCriticalSection(CRITICAL_SECTION *cs);
void WINAPI DeleteCriticalSection(CRITICAL_SECTION *cs);

typedef DWORD (*LPTHREAD_START_ROUTINE)(void *);
HANDLE WINAPI CreateThread(void *sec, DWORD stack, LPTHREAD_START_ROUTINE fn, void *arg, DWORD flags, DWORD *id);
/* 2009BD */ HANDLE WINAPI CreateEventA(void *sec, BOOL manual, BOOL initial, const char *name);
/* 200A1E */ BOOL WINAPI SetEvent(HANDLE e);
/* 200A3E */ BOOL WINAPI ResetEvent(HANDLE e);
/* 200AF2 */ DWORD WINAPI WaitForSingleObject(HANDLE h, DWORD ms);

/* overlapped reads (the game's SXWad reader double-buffers the disc with them) */
typedef struct { DWORD Internal, InternalHigh, Offset, OffsetHigh; HANDLE hEvent; } OVERLAPPED;
#define ERROR_IO_PENDING 997
/* 2019E9 */ BOOL WINAPI GetOverlappedResult(HANDLE h, OVERLAPPED *ov, DWORD *got, BOOL wait);
/* 20197C */ DWORD WINAPI GetLastError(void);

/* 202F3A */ void WINAPI XMemFree(void *p, DWORD attrs);
void * WINAPI XMemAlloc(DWORD size, DWORD attrs);
/* start-up (agent w8) */
/* 201372 */ DWORD WINAPI XGetDiskSectorSize(const char *root);
/* 201E35 */ DWORD WINAPI XGetLaunchInfo(DWORD *type, void *data);
/* 20098D */ void WINAPI GetSystemTimeAsFileTime(void *ft);        /* KeQuerySystemTime */
/* 1FF17A */ BOOL WINAPI GetFileTime(HANDLE h, void *create, void *access, void *write);
/* 1FE8E5 */ HANDLE WINAPI CreateFile(const char *name, DWORD access, DWORD share, void *sec, DWORD disp, DWORD flags, HANDLE t);
/* 247A2D */ int WINAPI DirectSoundCreate(void *guid, void **ds, void *unk);
typedef struct { DWORD dwLength, dwMemoryLoad, dwTotalPhys, dwAvailPhys, dwTotalPageFile, dwAvailPageFile, dwTotalVirtual, dwAvailVirtual; } MEMORYSTATUS;
/* 200E51 */ void WINAPI GlobalMemoryStatus(MEMORYSTATUS *ms);
#endif
