/* xact_io_p2.c (p2, round 7): the sound engine's file I/O callbacks. SoundMgr_Init (1066A0) installs the pair at
 * 3434C0 / 3434C4 in XACT's file I/O table (instead of the plain ReadFile / GetOverlappedResult) and saves its thread
 * id at 552728. A read that fails for any reason other than "still pending" means a dirty disc: on the thread that
 * initialised the sound, the dirty-disc screen (which does not return); on any other thread, the failing call's name
 * is left at 5522E8 for the main loop, which then reboots, and the thread sleeps for ever. The Vita's sound engine is
 * native (src/platform/vita/snd) and does not call these; they are here because the original's data points at them. */
#include "../platform/xapi/xapi.h"
#ifndef GLOBAL
#define GLOBAL(type, name) extern type name
#endif
#ifdef DECOMP_TEST
#define DirtyDisc_ShowScreen p2o_DirtyDisc_ShowScreen   /* the original (tests/test_xact_io_p2.py stubs it) */
#endif
void DirtyDisc_ShowScreen(void);                     /* 108470 (does not return) */
GLOBAL(const char *, g_bRebootToDash5522E8);                  /* 5522E8: the name of the call that failed (non-zero: reboot) */
GLOBAL(DWORD, g_dwSoundInitThread);                  /* 552728: the thread that ran SoundMgr_Init */
#define ERROR_IO_INCOMPLETE 996

/* 1065B0: XACTIO_ReadFile */
BOOL WINAPI XACTIO_ReadFile(HANDLE h, void *buf, DWORD n, DWORD *got, OVERLAPPED *ov)
{
    if (ReadFile(h, buf, n, got, ov)) return 1;
    DWORD e = GetLastError();
    if (e == ERROR_IO_PENDING || e == ERROR_IO_INCOMPLETE) return 0;
    if (GetCurrentThreadId() == g_dwSoundInitThread) DirtyDisc_ShowScreen();
    g_bRebootToDash5522E8 = "XACT - ReadFile";
    for (;;) Sleep(1000);
}

/* 106630: XACTIO_GetOverlappedResult */
BOOL WINAPI XACTIO_GetOverlappedResult(HANDLE h, OVERLAPPED *ov, DWORD *got, BOOL wait)
{
    if (GetOverlappedResult(h, ov, got, wait)) return 1;
    DWORD e = GetLastError();
    if (e == ERROR_IO_PENDING || e == ERROR_IO_INCOMPLETE) return 0;
    if (GetCurrentThreadId() == g_dwSoundInitThread) DirtyDisc_ShowScreen();
    g_bRebootToDash5522E8 = "XACT - GetOverlappedResult";
    for (;;) Sleep(1000);
}
