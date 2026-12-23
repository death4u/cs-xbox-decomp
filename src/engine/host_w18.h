/* host_w18.h - the host frame (agent w18): Host_FilterTime, Host_Speeds and the client/server frame functions
 * Host_RunFrame calls.  Builds on w8's, w13's and w14's headers. */
#ifndef HOST_W18_H
#define HOST_W18_H
#include "w14.h"
#include "startup_w13.h"
#include "w18_test_redirect.h"   /* last: undoes earlier redirects of the functions w18 defines */

/* host.c */
GLOBAL(double, oldrealtime);                /* 6CDFF0 */
GLOBAL(int, cls_timedemo);                  /* 78545C */
GLOBAL(int, cls_demoplayback);              /* 785458 */
GLOBAL(int, isDedicated);                   /* 5EF670 */
GLOBAL(int, cl_maxclients);                 /* 778A5C */

#endif
