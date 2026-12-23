#ifndef CLIENT_PLAYERS_C2_H
#define CLIENT_PLAYERS_C2_H
/* the players of the Xbox session (0x60 bytes each) */
typedef struct { CNetPlayer *first, *last; } netplayers_t;
GLOBAL(netplayers_t, g_NetPlayers);          /* 554244 */
#endif
