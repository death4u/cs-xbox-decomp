#ifndef XONLINE_C2_H
#define XONLINE_C2_H
/* xonline_c2.h - the parts of XNet, Winsock, the Xbox voice library (XHV) and Xbox Live that the front end uses.  Everything that is
 * declared here is external: the Vita port has to supply something else. */
#include "cbase_c2.h"
#ifndef UI_WCHAR16
#define UI_WCHAR16
typedef unsigned short wchar16;
#endif
typedef struct { unsigned qwUserIDLow, qwUserIDHigh, dwUserFlags; } XUID_;
enum { XONLINE_USER_GUEST_MASK = 3, XONLINE_USER_VOICE_NOT_ALLOWED = 0x10000 };
static inline int XUID_SameUser(const XUID_ *a, const XUID_ *b) { return a->qwUserIDLow == b->qwUserIDLow && a->qwUserIDHigh == b->qwUserIDHigh; }
static inline int XUID_MayTalk(const XUID_ *id) { return !(id->dwUserFlags & XONLINE_USER_VOICE_NOT_ALLOWED) && !(id->dwUserFlags & XONLINE_USER_GUEST_MASK); }

/* XNet: secure sessions between Xbox consoles */
typedef struct { unsigned low, high; } XNetId;            /* XNKID, and the random numbers that identify a console */
typedef struct { unsigned data[4]; } XNetKey;             /* XNKEY */
typedef struct { unsigned data[9]; } XNetAddr;            /* XNADDR */
typedef struct { short family; unsigned short port; unsigned address; unsigned zero[2]; } SockAddr;   /* SOCKADDR_IN */
typedef struct { byte cfgSizeOfStruct, cfgFlags, cfgPrivatePoolSizeInPages, cfgEnetReceiveQueueLength, cfgIpFragMaxSimultaneous,
    cfgIpFragMaxPacketDiv256, cfgSockMaxSockets, cfgSockDefaultRecvBufsizeInK, cfgSockDefaultSendBufsizeInK, cfgKeyRegMax, cfgSecRegMax,
    cfgQosDataLimitDiv4; } XNetStartupParams;
enum { XNET_STARTUP_BYPASS_SECURITY = 1, XNET_ETHERNET_LINK_ACTIVE = 1 };
enum { XNET_CONNECT_STATUS_IDLE, XNET_CONNECT_STATUS_PENDING, XNET_CONNECT_STATUS_CONNECTED, XNET_CONNECT_STATUS_LOST };
enum { AF_INET_ = 2, SOCK_STREAM_ = 1, SOCK_DGRAM_ = 2, IPPROTO_TCP_ = 6, IPPROTO_UDP_ = 17, IPPROTO_VDP_ = 254, FIONBIO_ = 0x8004667E, SOL_SOCKET_ = 0xFFFF, SO_BROADCAST_ = 0x20, INADDR_BROADCAST_ = -1, SOCKET_NONE = -1 };
static inline int XNetId_Equal(const XNetId *a, const XNetId *b) { return a->low == b->low && a->high == b->high; }
static inline int XNetAddr_Equal(const XNetAddr *a, const XNetAddr *b) { int i = 0; while (i < 9 && a->data[i] == b->data[i]) i++; return i == 9; }
int XNetStartup(const XNetStartupParams *params);
int XNetRandom(void *buffer, int size);
int XNetCreateKey(XNetId *id, XNetKey *key);
int XNetRegisterKey(const XNetId *id, const XNetKey *key);
int XNetUnregisterKey(const XNetId *id);
int XNetXnAddrToInAddr(const XNetAddr *from, const XNetId *session, unsigned *address);
int XNetInAddrToXnAddr(unsigned address, XNetAddr *to, XNetId *session);
int XNetInAddrToString(unsigned address, char *text, int size);
int XNetGetTitleXnAddr(XNetAddr *address);
int XNetConnect(unsigned address);
int XNetGetConnectStatus(unsigned address);
int XNetGetEthernetLinkStatus(void);
int WSAStartup_xb(int version, void *data);
int WSAGetLastError_xb(void);
int socket_xb(int family, int type, int protocol);
int closesocket_xb(int s);
int ioctlsocket_xb(int s, int command, int *argument);
int setsockopt_xb(int s, int level, int option, const void *value, int size);
int bind_xb(int s, const SockAddr *address, int size);
int connect_xb(int s, const SockAddr *address, int size);
int listen_xb(int s, int backlog);
int accept_xb(int s, SockAddr *address, int *size);
int recv_xb(int s, void *buffer, int size, int flags);
int recvfrom_xb(int s, void *buffer, int size, int flags, SockAddr *from, int *fromSize);
int send_xb(int s, const void *buffer, int size, int flags);
int sendto_xb(int s, const void *buffer, int size, int flags, const SockAddr *to, int toSize);
unsigned short htons_xb(int port);
SockAddr *SockAddr_Set(SockAddr *self, const unsigned *address, int port);                       /* 0B9150 (result, address, port) */
int Socket_Select(int *readable, const int *s, int *writable, int *failed);                    /* 0C80C0 */

/* XHV: voice chat */
typedef struct XHVEngine_s XHVEngine;
typedef struct { int maxRemoteTalkers, maxLocalTalkers, maxCompressedBuffers, flags; void *effectImage; int effectsStart, outOfSyncThreshold, customVAD, bufferLockTime; } XHVParams;
typedef struct { int mixBin, volume; } MixBinVolume;
typedef struct { int count; const MixBinVolume *volumes; } MixBins;
enum { XHV_VOICE_PRIORITY_NEVER = -1, XHV_VOICE_PRIORITY_MAX = 0, XHV_TV_SPEAKERS = 4, MIXBIN_FRONT_CENTER = 2, DSBVOLUME_MIN_ = -10000 };
enum { XHV_COMMUNICATOR_INSERTED = 0, XHV_COMMUNICATOR_REMOVED = 1 };
GLOBAL(const void *const, XHV_INACTIVE_MODE);      /* 322048 */
GLOBAL(const void *const, XHV_VOICECHAT_MODE);     /* 3220B8 */
GLOBAL(const void *const, XHV_LOOPBACK_MODE);      /* 322124 */
int XHVEngineCreate(const XHVParams *params, XHVEngine **engine);
int XHVEngine_EnableProcessingMode(XHVEngine *engine, const void *mode);
int XHVEngine_SetCallbackInterface(XHVEngine *engine, void *callbacks);
int XHVEngine_RegisterLocalTalker(XHVEngine *engine, int port);
int XHVEngine_UnregisterLocalTalker(XHVEngine *engine, int port);
int XHVEngine_SetProcessingMode(XHVEngine *engine, int port, const void *mode);
int XHVEngine_SetVoiceMask(XHVEngine *engine, int port, const float *mask);
int XHVEngine_GetLocalTalkerStatus(XHVEngine *engine, int port, void *status);
int XHVEngine_RegisterRemoteTalker(XHVEngine *engine, XUID_ player);
int XHVEngine_UnregisterRemoteTalker(XHVEngine *engine, XUID_ player);
int XHVEngine_GetRemoteTalkers(XHVEngine *engine, unsigned *count, XUID_ *players);
int XHVEngine_SubmitIncomingVoice(XHVEngine *engine, XUID_ player, const void *data, int size);
int XHVEngine_SetPlaybackStreamVolumes(XHVEngine *engine, XUID_ player, int port, const MixBins *volumes);
int XHVEngine_SetPlaybackMixBins(XHVEngine *engine, XUID_ player, const MixBins *volumes);
int XHVEngine_SetPlaybackPriority(XHVEngine *engine, XUID_ player, int port, int priority);
int XHVEngine_DoWork(XHVEngine *engine);

/* XOnline */
typedef struct { XUID_ xuid; int m_xC; } LiveMute;                                 /* XONLINE_MUTELISTUSER */
enum { XONLINE_E_TASK_SUCCESS = 0x1500F0 };
enum { LIVE_MUTES_MAX = 250 };
enum { FRIENDSTATE_FLAG_ONLINE = 1, FRIENDSTATE_FLAG_PLAYING = 2, FRIENDSTATE_FLAG_VOICE = 8, FRIENDSTATE_FLAG_JOINABLE = 0x10 };
int XOnlineTaskContinue(void *task);
int XOnlineTaskClose(void *task);
int XOnlineMutelistStartup(void *event, void **task);
int XOnlineMutelistGet(int user, int maxUsers, void *event, void **task, LiveMute *users, unsigned *count);
int XOnlineMutelistAdd(int user, XUID_ player);
int XOnlineMutelistRemove(int user, XUID_ player);
int LiveEngine_SetPresence(struct LiveEngine_s *engine, int user, int state, XNetId session, const void *data, int size);
/* UIX: the ready-made user interface of Xbox Live (sign-in, friends) */
typedef struct LiveEngine_s LiveEngine;
typedef struct { const void *feature; int reason, result; void *data; } LiveExitInfo;
enum { UIX_DOWORK_RENDER = 1, UIX_DOWORK_REBOOT = 4, UIX_DOWORK_EXIT = 8, UIX_DOWORK_INPUT = 0x10 };
enum { UIX_EXIT_LOGON_SUCCEEDED = 1, UIX_EXIT_LOGON_FAILED, UIX_EXIT_LOGON_REBOOT, UIX_EXIT_CANCELLED, UIX_EXIT_JOIN_FRIEND, UIX_EXIT_QUIT_GAME, UIX_EXIT_SIGNED_OUT };
enum { UIX_PROPERTY_SHOW = 0, UIX_PROPERTY_IN_LIVE_GAME = 2 };
enum { UIX_NOTIFY_FRIEND_REQUEST = 0x10000, UIX_NOTIFY_GAME_INVITE = 0x20000 };
GLOBAL(const void *const, UIX_LOGON_FEATURE);        /* 321F04 */
GLOBAL(const void *const, UIX_FRIENDS_FEATURE);      /* 321EC8 */
int UIXCreateLiveEngine(const char *file, int language, LiveEngine **engine);
int LiveEngine_Release(LiveEngine *engine);
int LiveEngine_SetFontPlugin(LiveEngine *engine, void *plugin);
int LiveEngine_SetAudioPlugin(LiveEngine *engine, void *plugin);
int LiveEngine_EnableFeature(LiveEngine *engine, const void *feature);
int LiveEngine_StartFeature(LiveEngine *engine, const void *feature, const void *params);
int LiveEngine_SetProperty(LiveEngine *engine, int property, int value);
int LiveEngine_SetInput(LiveEngine *engine, int port, const void *gamepad);
int LiveEngine_DoWork(LiveEngine *engine, unsigned *flags);
int LiveEngine_Render(LiveEngine *engine, void *surface);
int LiveEngine_GetNotifications(LiveEngine *engine, int user, int x, unsigned *notifications);
int LiveEngine_GetExitInfo(LiveEngine *engine, LiveExitInfo *info);
int LiveEngine_Reboot(LiveEngine *engine, int x);
int LiveEngine_LogOff(LiveEngine *engine);
int LiveEngine_OpenFriends(LiveEngine *engine, int user, void **friends);     /* the list of friends, loaded in the background */
int XFriends_IsReady(void *friends);
int XFriends_HasChanged(void *friends);
int XFriends_Refresh(void *friends);
int XFriends_Close(void *friends);
typedef struct { XUID_ xuid; char name[16]; char m_x1C[0x70 - 0x1C]; } LiveUserInfo;   /* XONLINE_USER */
enum { LIVE_USERS_STORED = 16, LIVE_LOGON_USERS = 4 };
int XOnlineStartup(const void *params);
int XOnlineGetUsers(LiveUserInfo *users, unsigned *count);
int XOnlineFriendsGetAcceptedGameInvite(void *invite);
int XOnlineFriendsRequest(int user, XUID_ player);
int XOnlineGetServiceInfo(int service, void *info);
int XOnlineGetLogonState(void *state);
int XGetDevices_xb(const void *type);
int XGetDeviceChanges_xb(const void *type, unsigned *inserted, unsigned *removed);
GLOBAL(const byte, XDEVICE_TYPE_VOICE_MICROPHONE_[]);   /* 318374 */
GLOBAL(const byte, XDEVICE_TYPE_VOICE_HEADPHONE_[]);    /* 318380 */

/* the state of the Live connection; LiveAccount: one for each controller */
typedef struct { char name[16]; XUID_ xuid; int signedIn, headset, guest; } LiveAccount;
typedef struct XBFont_s { char m_x0[0xB8]; } XBFont;
typedef struct { void *task, *task2; int state; } LiveDownload;
typedef struct XOnline_s XOnline;
typedef struct {
    int (THISCALL *Initialize)(XOnline *);
    int (THISCALL *Frame)(XOnline *);
    int (THISCALL *Render)(XOnline *);
} XOnlineVtbl;
enum { LIVE_SIGNING_IN, LIVE_SIGNED_IN, LIVE_SIGN_IN_FAILED, LIVE_NOT_SIGNED_IN, LIVE_NEEDS_PASSCODE, LIVE_STATUS_5 };
struct XOnline_s {                        /* derived from the CXBApplication of the Xbox samples */
    const XOnlineVtbl *vtbl;
    struct { int width, height, format, backBuffers, multiSample, swapEffect; int m_x1C[2]; int autoDepthStencil, depthFormat; int m_x2C[7]; } display;   /* 04 */
    void *d3d, *device, *backBuffer;      /* 48 */
    int m_x54[7];
    short m_x70;
    char m_x72[0x9C - 0x72];
    int m_x9C, m_xA0;
    char m_xA4[0x188 - 0xA4];
    LiveEngine *engine;                   /* 188 */
    char m_x18C[4];
    XBFont font;                          /* 190 */
    unsigned workFlags;                   /* 248 */
    LiveAccount accounts[LIVE_LOGON_USERS];   /* 24C */
    unsigned microphones, headphones;     /* 2EC: a bit for each controller */
    int hasServiceInfo;                   /* 2F4 */
    byte fromLauncher, m_x2F9;            /* 2F8 */
    const wchar16 *friendsLabel;          /* 2FC */
    byte m_x300, m_x301;
    void *task;                           /* 304 */
    LiveDownload download;                /* 308 */
    byte inputBlocked, silent, hasInvite, inviteShown;   /* 314: silent: signs in without the screens of UIX */
    struct { char friend_[0x58]; XUID_ acceptedBy; char m_x64[8]; XUID_ player[LIVE_LOGON_USERS]; } invite;   /* 318 */
    char invitedName[16];                 /* 3B4 */
    byte rebootPending;                   /* 3C4 */
    int signedOn;                         /* 3C8 */
    int inLiveGame;                       /* 3CC */
    byte busy;                            /* 3D0: a feature of UIX runs */
    int status;                           /* 3D4 */
};
_Static_assert(sizeof(LiveAccount) == 0x28 && __builtin_offsetof(XOnline, engine) == 0x188 && __builtin_offsetof(XOnline, accounts) == 0x24C && __builtin_offsetof(XOnline, friendsLabel) == 0x2FC
    && __builtin_offsetof(XOnline, invitedName) == 0x3B4 && sizeof(XOnline) == 0x3D8, "XOnline");
#define g_XOnline (*(XOnline *)g_XOnline5616D0)
GLOBAL(byte, g_XOnline5616D0[]);                     /* 5616D0 */
const char *Live_FindSignedInUser(const XOnline *online);
const XUID_ *Live_SignedInXuid(const XOnline *online);
byte Live_SignedInUserIndex(const XOnline *online);
int Live_Frame(XOnline *online);
int Live_Init(XOnline *online);
int Live_Render(XOnline *online);
void Live_LogOff(XOnline *online);
void Live_StartLogon(XOnline *online, int mode, void *state);
void Live_ManageFriends(XOnline *online);
void Scr_F4CD0(void);
void Session_F79F0(void *leaderboard);
void Live_SetOnlineStatus(int online);
void Live_SetPresence(const byte *joinable, const byte *online, const byte *playing, const byte *voice, XOnline *live, int user, const XNetId *session);
/* what friends see of this player */
GLOBAL(byte, g_bPresenceVoice);                      /* 5BD9EC */
GLOBAL(byte, g_bPresencePlaying);                    /* 5BD9ED */
GLOBAL(byte, g_bPresenceOnline);                     /* 5BD9EE */
GLOBAL(byte, g_bPresenceJoinable);                   /* 5BD9EF */
GLOBAL(XNetId, g_PresenceSession);                   /* 5BD9F0 */
GLOBAL(int, g_PresenceState);                        /* 3A402C: as last sent */
static inline void Live_SendPresence(XOnline *live, int user)
{
    int state = 0;
    if (g_bPresenceJoinable) state |= FRIENDSTATE_FLAG_JOINABLE;
    if (g_bPresenceOnline) state |= FRIENDSTATE_FLAG_ONLINE;
    if (g_bPresencePlaying) state |= FRIENDSTATE_FLAG_PLAYING;
    if (g_bPresenceVoice) state |= FRIENDSTATE_FLAG_VOICE;
    if (g_PresenceState == state) return;
    g_PresenceState = state;
    LiveEngine_SetPresence(live->engine, user, state, g_PresenceSession, NULL, 0);
}
#endif
