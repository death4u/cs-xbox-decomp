/* secure_c2.h - the download of the security module from Valve's "secure master" servers (GoldSrc).  Left over from the PC engine: nothing
 * answers any more */
#ifndef SECURE_C2_H
#define SECURE_C2_H
#include "cl_w11.h"
#include "cl_w15.h"
#ifndef NULL
#define NULL ((void *)0)
#endif
typedef struct { byte *data; int size; byte md5[16]; } securemodule_t;           /* a module in memory */
typedef struct secureadr_s { netadr_t adr; struct secureadr_s *next; } secureadr_t;
_Static_assert(sizeof(secureadr_t) == 0x18, "secureadr_t");
enum {
    SECURE_IDLE, SECURE_CHALLENGE, SECURE_GET, SECURE_NEXT, SECURE_ABORT,        /* requests, repeated until they are answered */
    SECURE_FAILED, SECURE_COMPLETE,                                              /* results of a download */
    SECURE_VERIFY, SECURE_VALID, SECURE_INVALID                                  /* the question whether a module is current */
};
typedef struct {
    const securemodule_t *cached;         /* the module we have already */
    byte *buffer;                         /* +04 */
    int state;                            /* +08 */
    securemodule_t *result;               /* +0C */
    int challenge;                        /* +10 */
    const char *filename;                 /* +14 */
    int size;                             /* +18 */
    unsigned retries;                     /* +1C */
    int received;                         /* +20 */
    int pad;
    double lastrequest;                   /* +28 */
    byte md5[16];                         /* +30 */
} secure_t;
_Static_assert(sizeof(secure_t) == 0x40, "secure_t");
GLOBAL(secure_t, g_secure);               /* 4E50B0 */
GLOBAL(secureadr_t *, g_secureMasters);   /* 552008 */
GLOBAL(double, g_secureDelay);            /* 552000: seconds between two blocks */
GLOBAL(float, g_secureInterval);          /* 37A100: seconds between two checks, set by the server */
GLOBAL(netadr_t, g_secureUpdateAdr);      /* 5E6440: the server the module reports to */
void Secure_NextMaster(void);
void Secure_AddMaster(const netadr_t *adr);
void Secure_LoadMasters(void);
void Secure_PickMaster(void);
void Secure_VerifyModule(const byte *md5);
int Secure_ReadUpdateAddress(netadr_t *adr);
int Secure_IsDownloading(void);
void Secure_FinishDownload(void);
void Secure_SendRequest(void);
byte *Secure_DownloadFile(const char *filename, int writeFile);
void Secure_BeginDownload(const char *filename, const securemodule_t *cached, securemodule_t *result);
int Secure_DownloadModule(const char *filename, securemodule_t *result);
#endif
