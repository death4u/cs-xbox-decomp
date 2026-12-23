#ifndef LIVE_C2_H
#define LIVE_C2_H
/* live_c2.h - Xbox Live as far as the menus use it.  All functions that are named here are external: the Vita port has to supply
 * something else for them. */
#include "ui_c2.h"
typedef struct { unsigned qwUserIDLow, qwUserIDHigh, dwUserFlags; } XUID_;
typedef struct { int signedIn; int m_x4; int guest; int m_xC[7]; } LiveUser;           /* only the fields the menus read */
typedef struct { const wchar16 *lpStringParam; } FeedbackParams;
typedef struct { char m_x0[88]; } LiveFriend;
enum { XONLINE_E_TASK_SUCCESS = 0x1500F0, XONLINE_E_FRIENDS_LIST_FULL = 0x80152002 };
enum { FRIENDSTATE_SENTREQUEST = 0x40000000 };
typedef enum {
    FEEDBACK_NEG_NICKNAME, FEEDBACK_NEG_GAMEPLAY, FEEDBACK_NEG_SCREAMING, FEEDBACK_NEG_HARASSMENT, FEEDBACK_NEG_LEWDNESS,
    FEEDBACK_POS_ATTITUDE, FEEDBACK_POS_SESSION, FEEDBACK_NEG_STAFF
} FeedbackType;
/* the names of the dialogs and the commands that open them; one table for each of the two menus */
enum {
    LIVEUI_PLAYERS_LIST, LIVEUI_PLAYER_OPTIONS, LIVEUI_HOST_OPTIONS, LIVEUI_SWITCH_CONFIRM, LIVEUI_KICK_CONFIRM, LIVEUI_FEEDBACK,
    LIVEUI_FEEDBACK_CONFIRM, LIVEUI_COMPLAINT_CONFIRM, LIVEUI_OPEN_HOST_OPTIONS, LIVEUI_OPEN_PLAYER_OPTIONS, LIVEUI_OPEN_FRIENDS_FULL,
    LIVEUI_COMPLAINT_SENDING, LIVEUI_FEEDBACK_SENDING, LIVEUI_COMPLAINT_ERROR, LIVEUI_FEEDBACK_ERROR, LIVEUI_COMPLAINT_SENT,
    LIVEUI_FEEDBACK_SENT, LIVEUI_NAMES
};
GLOBAL(const char *, g_FrontEndLiveNames[LIVEUI_NAMES]);   /* 37B040 */
GLOBAL(const char *, g_InGameLiveNames[LIVEUI_NAMES]);     /* 37B088 */
GLOBAL(byte, g_bFrontEnd);                                 /* 5619C8: the menus in front of the game are up */
GLOBAL(byte, g_GameSession[]);                             /* 554208 */
GLOBAL(int, g_bSessionHost);                               /* 5542DC */
/* the player that was picked in the list of players */
GLOBAL(char, g_LivePlayerName[16]);                        /* 561AA8 */
GLOBAL(XUID_, g_LivePlayerId);                             /* 561AB8 */
GLOBAL(byte, g_bLivePlayerNoFriend);                       /* 561AC4 */
GLOBAL(int, g_LivePlayerFriendState);                      /* 561AC8 */
GLOBAL(void *, g_pFriendsTask);                            /* 561ACC */
GLOBAL(int, g_LiveFeedbackType);                           /* 561B80 */
GLOBAL(void *, g_hFeedbackTask);                           /* 561B84 */
GLOBAL(LiveUser, g_LiveUsers[4]);                          /* 561938 */
static inline const char *LiveUI_Name(int i) { return g_bFrontEnd ? g_FrontEndLiveNames[i] : g_InGameLiveNames[i]; }
static inline int LiveUI_IsComplaint(int type) { return type < FEEDBACK_POS_ATTITUDE || type > FEEDBACK_NEG_STAFF; }
byte GameSession_IsMuted(void *self, const XUID_ *player);
void GameSession_SetMuted(void *self, const XUID_ *player, int muted);
int XOnlineTaskContinue(void *task);
int XOnlineTaskClose(void *task);
int XOnlineFeedbackSend(int user, XUID_ to, int type, const FeedbackParams *params, void *event, void **task);
int XFriends_Request(void *friends, XUID_ player);
int XFriends_Find(void *friends, XUID_ player, LiveFriend *result);
int XFriends_Remove(void *friends, const LiveFriend *entry);
int wsprintfA(char *, const char *, ...);
int MultiByteToWideChar(int codePage, int flags, const char *text, int length, wchar16 *wide, int size);
#endif
