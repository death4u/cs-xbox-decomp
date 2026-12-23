/* live_download_c2.c - Xbox Live: is there new content, and the start of the downloader */
#include "../dlls/cbase_c2.h"
enum { LIVEDOWNLOAD_NONE, LIVEDOWNLOAD_ASKING, LIVEDOWNLOAD_NEW_CONTENT, LIVEDOWNLOAD_NOTHING };
enum { ONLINE_E_FAIL = 0x80004005, ONLINE_S_OFFERING_NEW_CONTENT = 0x153101 };
typedef struct { void *enumeration, *question; int state; } LiveDownload;
/* what a program finds when another has started it (LAUNCH_DATA), here for the downloader */
typedef struct {
    unsigned id;                          /* 000: "10ld" */
    int m_x4;
    byte pad;                             /* 008: the controller of the player */
    char m_x9[7];
    byte logonState[0x1F4];               /* 010: so that nobody has to sign in again */
    byte data[0x9FC];                     /* 204: given back when the game is started again */
} DownloaderLaunchData;
_Static_assert(sizeof(DownloaderLaunchData) == 0xC00, "DownloaderLaunchData");
GLOBAL(byte, g_XOnline5616D0[]);
#define g_bOnlineSilent g_XOnline5616D0[0x315]              /* XOnline::silent */
int XOnlineTaskContinue(void *task);
int XOnlineTaskClose(void *task);
int XOnlineOfferingIsNewContentAvailable(unsigned kinds, void *event, void **task);
int XOnlineOfferingEnumerateGetResults(void *task, void **offerings, int *count, int *partial);
int XOnlineGetLogonState(void *state);
int XLaunchNewImageA(const char *image, const void *launchData);
void SetLastError(int error);
void Live_Shutdown(void *online);

/* 0E16C0: Xbox_LaunchDownloader (comes back only when that failed) */
void Xbox_LaunchDownloader(const void *launchData, int size, int pad)
{
    DownloaderLaunchData launch;
    if (launchData && (unsigned)size > sizeof(launch.data)) return;
    memset(&launch, 0, sizeof(launch));
    launch.id = 'dl01';
    launch.m_x4 = -1;
    launch.pad = pad;
    if (launchData) memcpy(launch.data, launchData, size);
    if (!g_bOnlineSilent) XOnlineGetLogonState(launch.logonState);
    Live_Shutdown(g_XOnline5616D0);
    SetLastError(XLaunchNewImageA("D:\\downloader.xbe", &launch));
}

/* 0E1770: LiveDownload_Start */
void LiveDownload_Start(LiveDownload *self)
{
    if (self->enumeration) {
        XOnlineTaskClose(self->enumeration);
        self->enumeration = NULL;
    }
    if (self->question) {
        XOnlineTaskClose(self->question);
        self->question = NULL;
    }
    self->state = LIVEDOWNLOAD_NONE;
    if (XOnlineOfferingIsNewContentAvailable(0xFFFFFFFF, NULL, &self->question) >= 0) self->state = LIVEDOWNLOAD_ASKING;
}

/* 0E17D0: LiveDownload_Continue */
int LiveDownload_Continue(LiveDownload *self)
{
    void *offerings = NULL;
    int count, partial, error, result = ONLINE_E_FAIL;
    if (self->state != LIVEDOWNLOAD_ASKING) return ONLINE_E_FAIL;
    if (self->enumeration) {
        result = XOnlineTaskContinue(self->enumeration);
        if (!result) return result;
        error = XOnlineOfferingEnumerateGetResults(self->enumeration, &offerings, &count, &partial);
        if (error < 0) return error;
        XOnlineTaskClose(self->enumeration);
        self->enumeration = NULL;
        return XOnlineOfferingIsNewContentAvailable(0xFFFFFFFF, NULL, &self->question);
    }
    if (self->question) {
        result = XOnlineTaskContinue(self->question);
        if (!result) return result;
        self->state = result == ONLINE_S_OFFERING_NEW_CONTENT ? LIVEDOWNLOAD_NEW_CONTENT : LIVEDOWNLOAD_NOTHING;
        XOnlineTaskClose(self->question);
        self->question = NULL;
    }
    return result;
}
