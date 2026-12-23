#ifndef LIVE_PLAYERS_C2_H
#define LIVE_PLAYERS_C2_H
/* live_players_c2.h - the list of players over Xbox Live: those of this game and those met in the last games */
#include "live_c2.h"
enum { RECENT_PLAYERS = 26, RECENT_NONE = 0xFFFF, RECENT_VERSION = 1 };
/* an array whose entries hang in two lists: those in use, latest first, and none */
typedef struct { unsigned short first, last; int count; } RecentList;
typedef struct { unsigned short prev, next; } RecentLink;
typedef struct { RecentList *list; RecentLink *links; } RecentQueue;
typedef struct { char name[16]; XUID_ user; int m_x1C, m_x20; } RecentPlayer;
typedef struct { int internal, internalHigh, offset, offsetHigh; void *event; } Overlapped;       /* OVERLAPPED */
typedef struct {
    /* the content of the file */
    int m_version;
    RecentList m_list;
    RecentLink m_links[RECENT_PLAYERS];
    RecentPlayer m_players[RECENT_PLAYERS];          /* 74 */
    /* the rest */
    void *m_file;                                    /* 41C */
    Overlapped m_overlapped;
    byte m_bWriting;                                 /* 434 */
    RecentQueue m_queue;                             /* 438: points into the object */
    unsigned short m_capacity;                       /* 440 */
} RecentPlayers;
enum { RECENT_FILE_SIZE = __builtin_offsetof(RecentPlayers, m_file) };
_Static_assert(RECENT_FILE_SIZE == 0x41C && __builtin_offsetof(RecentPlayers, m_queue) == 0x438, "RecentPlayers");
#define g_Recent (*(RecentPlayers *)g_RecentPlayers)

enum { PLAYERCOLUMN_NAME, PLAYERCOLUMN_TEAM, PLAYERCOLUMN_VOICE, PLAYERCOLUMN_FRIEND, PLAYERCOLUMNS };
enum { TEAM_NAMES = 6, TEAMNAME_GONE = 5 };          /* of a player who is not in this game */
typedef struct {
    /* the player that is picked (g_LivePlayerName, g_LivePlayerId ...) */
    char m_name[16];
    XUID_ m_user;
    byte m_bNoRequest;                               /* 1C: a friend already */
    int m_friendState;                               /* 20 */
    void *m_friends;
    byte m_bOpen;                                    /* 28 */
    byte m_bHasTeamNames;
    WString m_teamNames[TEAM_NAMES];                 /* 2C */
    int m_xD4;
    int m_feedbackType;                              /* D8 */
    void *m_feedbackTask;
} LivePlayersList;
enum { PICKED_PLAYER_SIZE = __builtin_offsetof(LivePlayersList, m_friends) };
_Static_assert(sizeof(LivePlayersList) == 0xE0 && PICKED_PLAYER_SIZE == 0x24, "LivePlayersList");
#define g_LivePlayers (*(LivePlayersList *)g_LivePlayerName)
GLOBAL(const int, g_PlayerColumns[2][PLAYERCOLUMNS]);    /* 37B0CC: over the game, in front of the game (without teams) */
GLOBAL(float, g_LivePlayerText[4]);                  /* 385594 */
GLOBAL(float, g_LivePlayerBack[4]);                  /* 552EA8 */
void RecentPlayers_Reset(RecentPlayers *self);
byte RecentQueue_PushFront(RecentQueue *self, unsigned short index);
unsigned short RecentQueue_PopFront(RecentQueue *self);
unsigned short RecentQueue_PopBack(RecentQueue *self);
byte RecentQueue_Remove(unsigned short index, RecentQueue *self);
int LivePlayers_Column(int column);
byte LivePlayersList_PickSelected(LivePlayersList *self);
void Live_UpdateFriends(LivePlayersList *self, byte force);
void PlayerOptions_Show(void);
#endif
