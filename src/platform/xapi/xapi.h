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
/* 200DED */ DWORD WINAPI GetCurrentThreadId(void);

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

/* input: XInput / XPP (the game's copy at 0x318200-0x319800; agent w13). The Vita stand-in is xapi_input.c. */
typedef struct { DWORD reserved[4]; } XPP_DEVICE_TYPE;                /* XPP's device type descriptor */
extern XPP_DEVICE_TYPE XDEVICE_TYPE_GAMEPAD_TABLE;                    /* 31823C */
#define XDEVICE_TYPE_GAMEPAD (&XDEVICE_TYPE_GAMEPAD_TABLE)
#define XDEVICE_NO_SLOT 0
typedef struct { XPP_DEVICE_TYPE *DeviceType; DWORD dwPreallocCount; } XDEVICE_PREALLOC_TYPE;
typedef struct { uint8_t fAutoPoll_fInterruptOut; uint8_t bInputInterval, bOutputInterval, ReservedMBZ2; } XINPUT_POLLING_PARAMETERS;
typedef struct { uint16_t wButtons; uint8_t bAnalogButtons[8]; int16_t sThumbLX, sThumbLY, sThumbRX, sThumbRY; } XINPUT_GAMEPAD;
typedef struct __attribute__((packed)) { DWORD dwPacketNumber; XINPUT_GAMEPAD Gamepad; } XINPUT_STATE;   /* 0x16 */
typedef struct { uint16_t wLeftMotorSpeed, wRightMotorSpeed; } XINPUT_RUMBLE;
typedef struct { uint8_t SubType; uint16_t Reserved; union { XINPUT_GAMEPAD Gamepad; } In; union { XINPUT_RUMBLE Rumble; } Out; } XINPUT_CAPABILITIES;
#define XINPUT_GAMEPAD_DPAD_UP 0x01
#define XINPUT_GAMEPAD_DPAD_DOWN 0x02
#define XINPUT_GAMEPAD_DPAD_LEFT 0x04
#define XINPUT_GAMEPAD_DPAD_RIGHT 0x08
#define XINPUT_GAMEPAD_START 0x10
#define XINPUT_GAMEPAD_BACK 0x20
#define XINPUT_GAMEPAD_LEFT_THUMB 0x40
#define XINPUT_GAMEPAD_RIGHT_THUMB 0x80
enum { XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_B, XINPUT_GAMEPAD_X, XINPUT_GAMEPAD_Y, XINPUT_GAMEPAD_BLACK, XINPUT_GAMEPAD_WHITE,
       XINPUT_GAMEPAD_LEFT_TRIGGER, XINPUT_GAMEPAD_RIGHT_TRIGGER };
#define XINPUT_GAMEPAD_MAX_CROSSTALK 30
/* 3193A2 */ void WINAPI XInitDevices(DWORD count, const XDEVICE_PREALLOC_TYPE *types);
/* 3193A7 */ DWORD WINAPI XGetDevices(XPP_DEVICE_TYPE *type);
/* 319436 */ HANDLE WINAPI XInputOpen(XPP_DEVICE_TYPE *type, DWORD port, DWORD slot, XINPUT_POLLING_PARAMETERS *poll);
/* 319498 */ DWORD WINAPI XInputGetCapabilities(HANDLE h, XINPUT_CAPABILITIES *caps);
/* 319670 */ DWORD WINAPI XInputGetState(HANDLE h, XINPUT_STATE *state);

/* save games and signatures (agent w13; the Vita stand-in is xapi_save.c) */
typedef uint16_t WCHAR;
typedef struct { uint8_t Signature[20]; } XCALCSIG_SIGNATURE;
/* 1FFCB5 */ WCHAR *WINAPI lstrcpynW(WCHAR *dst, const WCHAR *src, int n);
/* 1FF75E */ DWORD WINAPI XCreateSaveGame(const char *root, const WCHAR *name, DWORD disposition, DWORD flags, char *path, unsigned pathsize);
/* 200046 */ HANDLE WINAPI XCalculateSignatureBegin(DWORD flags);
/* 20005A */ DWORD WINAPI XCalculateSignatureUpdate(HANDLE h, const void *data, DWORD size);
/* 2000A8 */ DWORD WINAPI XCalculateSignatureEnd(HANDLE h, XCALCSIG_SIGNATURE *sig);
/* save game enumeration and deletion (agent w51) */
typedef struct { DWORD lo, hi; } XFILETIME;
typedef struct {
    DWORD dwFileAttributes; XFILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime;
    DWORD nFileSizeHigh, nFileSizeLow, dwReserved0, dwReserved1;
    char cFileName[260], cAlternateFileName[14];
} XWIN32_FIND_DATAA;                               /* 0x140 */
typedef struct {
    XWIN32_FIND_DATAA fd;
    char szSaveGameDirectory[260];                 /* 140 */
    WCHAR szSaveGameName[128];                     /* 244 */
} XGAME_FIND_DATA;
/* 1FF9C1 */ DWORD WINAPI XDeleteSaveGame(const char *root, const WCHAR *name);
/* 1FFA91 */ HANDLE WINAPI XFindFirstSaveGame(const char *root, XGAME_FIND_DATA *data);
/* 1FFB9B */ BOOL WINAPI XFindNextSaveGame(HANDLE h, XGAME_FIND_DATA *data);
/* 1FFBE2 */ BOOL WINAPI XFindClose(HANDLE h);
/* 1FEFB8 */ DWORD WINAPI SetFilePointer(HANDLE h, int32_t dist, int32_t *dist_hi, DWORD method);
/* (agent w13) */
/* 20179E */ DWORD WINAPI XGetLanguage(void);
/* 2017D8 */ DWORD WINAPI XGetGameRegion(void);
/* 2012E4 */ DWORD WINAPI XQueryDriveD(void);      /* queries the D: symbolic link (NtOpen/QuerySymbolicLinkObject); result unused */
/* 2016D6 */ int WINAPI WideCharToMultiByte(unsigned cp, DWORD flags, const WCHAR *w, int nw, char *m, int nm, const char *def, BOOL *useddef);

/* Xbox WinSock / XNet (the game's copy at 0x263000-0x264000; agent w23).  Prefixed ws_ so the Vita's own BSD
 * socket names stay free.  The Vita stand-in (xapi_net.c) has no network: sockets fail with WSAENETDOWN, so only the
 * engine's loopback path (offline play with bots) carries packets. */
typedef struct { short sin_family; unsigned short sin_port; uint32_t sin_addr; char sin_zero[8]; } WS_SOCKADDR_IN;
#define WS_INVALID_SOCKET (-1)
#define WS_SOCKET_ERROR (-1)
#define WSAENETDOWN 10050
/* 2635CF */ int WINAPI WSAGetLastError(void);
/* 263056 */ int WINAPI ws_socket(int af, int type, int protocol);
/* 263061 */ int WINAPI ws_closesocket(int s);
/* 263077 */ int WINAPI ws_ioctlsocket(int s, long cmd, DWORD *argp);
/* 263082 */ int WINAPI ws_setsockopt(int s, int level, int optname, const char *optval, int optlen);
/* 26309C */ int WINAPI ws_bind(int s, const void *addr, int namelen);
/* 26310B */ int WINAPI ws_recvfrom(int s, char *buf, int len, int flags, void *from, int *fromlen);
/* 263134 */ int WINAPI ws_sendto(int s, const char *buf, int len, int flags, const void *to, int tolen);
/* 263F75 */ unsigned short WINAPI ws_htons(unsigned short v);   /* also the game's ntohs */
/* (agent w29) */
typedef struct { uint32_t ina; uint32_t inaOnline; unsigned short wPortOnline; unsigned char abEnet[6]; unsigned char abOnline[20]; } XNADDR;
#define XNET_GET_XNADDR_PENDING 0
#define XNET_GET_XNADDR_NONE 1
/* 26304B */ DWORD WINAPI XNetGetTitleXnAddr(XNADDR *p);
/* 263091 */ int WINAPI ws_getsockname(int s, void *name, int *namelen);
/* 2630C8 */ int WINAPI ws_select(int nfds, void *readfds, void *writefds, void *exceptfds, const void *timeout);
/* 263E18 */ uint32_t WINAPI ws_inet_addr(const char *cp);
#endif
