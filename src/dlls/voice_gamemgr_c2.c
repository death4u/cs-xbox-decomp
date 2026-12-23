/* voice_gamemgr_c2.c - CVoiceGameMgr: who hears whom in voice chat (decompiled from default.xbe; HLSDK game_shared/voice_gamemgr.cpp) */
#include "gamerules_c2.h"
#include "cvar_c2.h"
enum { VOICE_MAX_PLAYERS = 17, VOICE_MAX_PLAYERS_DW = (VOICE_MAX_PLAYERS >> 5) + 1 };
typedef struct { unsigned m_DWords[VOICE_MAX_PLAYERS_DW]; } CPlayerBitVec;
typedef struct { unsigned *m_pDWords; int m_iBit; } CBitVecAccessor;
GLOBAL(CPlayerBitVec, g_PlayerModEnable);                          /* 561FCC: players with the voice module on */
GLOBAL(CPlayerBitVec, g_SentBanMasks[VOICE_MAX_PLAYERS]);          /* 561FD0 */
GLOBAL(CPlayerBitVec, g_SentGameRulesMasks[VOICE_MAX_PLAYERS]);    /* 562018 */
GLOBAL(CPlayerBitVec, g_BanMasks[VOICE_MAX_PLAYERS]);              /* 562060: whom each player does not want to hear */
GLOBAL(CPlayerBitVec, g_bWantModEnable);                           /* 5620A4 */
GLOBAL(cvar_t, voice_serverdebug);                                 /* 37B228 */
GLOBAL(cvar_t, sv_alltalk);                                        /* 37B23C */
GLOBAL(void *, CVoiceGameMgr_vtbl[]);                              /* 343220 */
int sscanf(const char *, const char *, ...);
int _vsnprintf(char *, unsigned, const char *, __builtin_va_list);
void CBitVecAccessor_Set(const CBitVecAccessor *self, int value);
static inline int CBitVec_Get(const CPlayerBitVec *self, int i) { return (self->m_DWords[i >> 5] & 1 << (i & 31)) != 0; }
static inline void CBitVec_Set(CPlayerBitVec *self, int i, int value)
{
    if (value) self->m_DWords[i >> 5] |= 1 << (i & 31);
    else self->m_DWords[i >> 5] &= ~(1 << (i & 31));
}
static inline int CBitVec_Differs(const CPlayerBitVec *a, const CPlayerBitVec *b)
{
    int i;
    for (i = 0; i < VOICE_MAX_PLAYERS_DW; i++) if (a->m_DWords[i] != b->m_DWords[i]) return TRUE;
    return FALSE;
}

/* 102CA0: CBitVecAccessor_Set */
void CBitVecAccessor_Set(const CBitVecAccessor *self, int value)
{
    if (value) self->m_pDWords[self->m_iBit >> 5] |= 1 << (self->m_iBit & 31);
    else self->m_pDWords[self->m_iBit >> 5] &= ~(1 << (self->m_iBit & 31));
}

/* 102CE0: ENTINDEX_short */
int ENTINDEX_short(void *entity) { return g_engfuncs.pfnIndexOfEdict(ENT(((CBaseEntity *)entity)->pev)); }

/* 102D00: VoiceServerDebug */
void VoiceServerDebug(const char *pFmt, ...)
{
    char msg[4096];
    __builtin_va_list marker;
    if (voice_serverdebug.value == 0) return;
    __builtin_va_start(marker, pFmt);
    _vsnprintf(msg, sizeof(msg), pFmt, marker);
    __builtin_va_end(marker);
    g_engfuncs.pfnAlertMessage(1, "%s", msg);        /* at_console */
}

/* 102D80: CVoiceGameMgr_DeletingDestructor */
CVoiceGameMgr *CVoiceGameMgr_DeletingDestructor(CVoiceGameMgr *self, int flags)
{
    self->vtbl = CVoiceGameMgr_vtbl;
    if (flags & 1) free(self);
    return self;
}

/* 102DA0: CVoiceGameMgr_Destruct */
void CVoiceGameMgr_Destruct(CVoiceGameMgr *self) { self->vtbl = CVoiceGameMgr_vtbl; }

/* 102DB0: CVoiceGameMgr_Init */
byte CVoiceGameMgr_Init(CVoiceGameMgr *self, void *pHelper, int maxClients)
{
    self->m_pHelper = pHelper;
    self->m_nMaxPlayers = maxClients > VOICE_MAX_PLAYERS ? VOICE_MAX_PLAYERS : maxClients;
    g_engfuncs.pfnPrecacheModel("sprites/voiceicon.spr");
    self->m_msgPlayerVoiceMask = g_engfuncs.pfnRegUserMsg("VoiceMask", VOICE_MAX_PLAYERS_DW * 4 * 2);
    self->m_msgRequestState = g_engfuncs.pfnRegUserMsg("ReqState", 0);
    if (!g_engfuncs.pfnCVarGetPointer("voice_serverdebug")) g_engfuncs.pfnCVarRegister(&voice_serverdebug);
    if (!g_engfuncs.pfnCVarGetPointer("sv_alltalk")) g_engfuncs.pfnCVarRegister(&sv_alltalk);
    return TRUE;
}

/* 102E30: CVoiceGameMgr_ClientConnected */
void CVoiceGameMgr_ClientConnected(edict_t *pEdict)
{
    int index = g_engfuncs.pfnIndexOfEdict(pEdict) - 1, i;
    CBitVec_Set(&g_bWantModEnable, index, TRUE);
    for (i = 0; i < VOICE_MAX_PLAYERS; i++) CBitVec_Set(&g_SentGameRulesMasks[index], i, FALSE);
    for (i = 0; i < VOICE_MAX_PLAYERS; i++) CBitVec_Set(&g_SentBanMasks[index], i, FALSE);
}

/* 102EC0: CVoiceGameMgr_PlayerHasBlockedPlayer */
byte CVoiceGameMgr_PlayerHasBlockedPlayer(CVoiceGameMgr *self, CBasePlayer *pReceiver, CBasePlayer *pSender)
{
    int iReceiverIndex, iSenderIndex;
    if (!pReceiver || !pSender) return FALSE;
    iReceiverIndex = g_engfuncs.pfnIndexOfEdict(ENT(pReceiver->pev)) - 1;
    iSenderIndex = g_engfuncs.pfnIndexOfEdict(ENT(pSender->pev)) - 1;
    if (iReceiverIndex < 0 || iReceiverIndex >= self->m_nMaxPlayers || iSenderIndex < 0 || iSenderIndex >= self->m_nMaxPlayers) return FALSE;
    return CBitVec_Get(&g_BanMasks[iReceiverIndex], iSenderIndex);
}

/* 102F40: CVoiceGameMgr_ClientCommand - "vban" and "VModEnable" from the client's voice module; TRUE when handled */
byte CVoiceGameMgr_ClientCommand(CVoiceGameMgr *self, CBasePlayer *pPlayer, const char *cmd)
{
    int playerClientIndex = g_engfuncs.pfnIndexOfEdict(ENT(pPlayer->pev)) - 1;
    if (playerClientIndex < 0 || playerClientIndex >= self->m_nMaxPlayers) {
        VoiceServerDebug("CVoiceGameMgr::ClientCommand: cmd %s from invalid client (%d)\n", cmd, playerClientIndex);
        return TRUE;
    }
    if (stricmp(cmd, "vban") == 0 && g_engfuncs.pfnCmd_Argc() >= 2) {
        int i;
        for (i = 1; i < g_engfuncs.pfnCmd_Argc(); i++) {
            unsigned mask = 0;
            sscanf(g_engfuncs.pfnCmd_Argv(i), "%x", &mask);
            if (i <= VOICE_MAX_PLAYERS_DW) {
                VoiceServerDebug("CVoiceGameMgr::ClientCommand: vban (0x%x) from %d\n", mask, playerClientIndex);
                g_BanMasks[playerClientIndex].m_DWords[i - 1] = mask;
            } else VoiceServerDebug("CVoiceGameMgr::ClientCommand: invalid index (%d)\n", i);
        }
        return TRUE;
    }
    if (stricmp(cmd, "VModEnable") == 0 && g_engfuncs.pfnCmd_Argc() >= 2) {
        CBitVecAccessor enabled;
        VoiceServerDebug("CVoiceGameMgr::ClientCommand: VModEnable (%d)\n", atol(g_engfuncs.pfnCmd_Argv(1)) != 0);
        enabled.m_pDWords = g_PlayerModEnable.m_DWords;
        enabled.m_iBit = playerClientIndex;
        CBitVecAccessor_Set(&enabled, atol(g_engfuncs.pfnCmd_Argv(1)) != 0);
        CBitVec_Set(&g_bWantModEnable, playerClientIndex, FALSE);
        return TRUE;
    }
    return FALSE;
}

/* the player with this number, or NULL */
static inline CBaseEntity *VoicePlayerByIndex(int index)
{
    edict_t *edict;
    CBaseEntity *entity;
    if (!gpGlobals || index <= 0 || index > gpGlobals->maxClients) return NULL;
    edict = g_engfuncs.pfnPEntityOfEntIndex(index);
    if (!edict || edict->free) return NULL;
    entity = PRIVATE(edict);
    return entity && V_CBaseEntity_IsPlayer(entity) ? entity : NULL;
}

/* 1030E0: CVoiceGameMgr_UpdateMasks */
void CVoiceGameMgr_UpdateMasks(CVoiceGameMgr *self)
{
    byte bAllTalk;
    int iClient, iOther;
    self->m_UpdateInterval = 0;
    bAllTalk = g_engfuncs.pfnCVarGetFloat("sv_alltalk") != 0;
    for (iClient = 0; iClient < self->m_nMaxPlayers; iClient++) {
        CPlayerBitVec gameRulesMask;
        CBaseEntity *pPlayer = VoicePlayerByIndex(iClient + 1);
        if (!pPlayer) continue;
        if (CBitVec_Get(&g_bWantModEnable, iClient)) {
            MESSAGE_BEGIN(MSG_ONE, self->m_msgRequestState, NULL, ENT(pPlayer->pev));
            MESSAGE_END();
        }
        gameRulesMask.m_DWords[0] = 0;
        if (CBitVec_Get(&g_PlayerModEnable, iClient)) {
            for (iOther = 0; iOther < self->m_nMaxPlayers; iOther++) {
                CBaseEntity *pOther = VoicePlayerByIndex(iOther + 1);
                if (pOther && (bAllTalk || V_IVoiceGameMgrHelper_CanPlayerHearPlayer(self->m_pHelper, pPlayer, pOther))) CBitVec_Set(&gameRulesMask, iOther, TRUE);
            }
        }
        /* tell the client when something changed */
        if (CBitVec_Differs(&gameRulesMask, &g_SentGameRulesMasks[iClient]) || CBitVec_Differs(&g_BanMasks[iClient], &g_SentBanMasks[iClient])) {
            g_SentGameRulesMasks[iClient] = gameRulesMask;
            g_SentBanMasks[iClient] = g_BanMasks[iClient];
            MESSAGE_BEGIN(MSG_ONE, self->m_msgPlayerVoiceMask, NULL, ENT(pPlayer->pev));
            WRITE_LONG(gameRulesMask.m_DWords[0]);
            WRITE_LONG(g_BanMasks[iClient].m_DWords[0]);
            MESSAGE_END();
        }
        for (iOther = 0; iOther < self->m_nMaxPlayers; iOther++)
            g_engfuncs.pfnVoice_SetClientListening(iClient + 1, iOther + 1, CBitVec_Get(&gameRulesMask, iOther) && !CBitVec_Get(&g_BanMasks[iClient], iOther));
    }
}
