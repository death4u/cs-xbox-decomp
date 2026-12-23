/* voice_banmgr_c2.c: the list of the players whose voice is switched off, saved in voice_ban.dt (hlsdk game_shared/voice_banmgr.cpp) */
#include "cl_dll_c2.h"
#define BANMGR_FILEVERSION 1
#define VOICE_BAN_HASH_SIZE 256
typedef struct BannedPlayer { char m_PlayerID[16]; struct BannedPlayer *m_pPrev, *m_pNext; } BannedPlayer;
typedef struct { BannedPlayer m_PlayerHash[VOICE_BAN_HASH_SIZE]; } CVoiceBanMgr;     /* each chain is a ring through its head */
GLOBAL(const char *, g_pBanMgrFilename);         /* 380DA8 */
int Q_snprintf(char *, unsigned, const char *, ...);
void *fopen(const char *, const char *); int fread(void *, int, int, void *); int fwrite(const void *, int, int, void *); int fseek(void *, int, int); int ftell(void *); int fclose(void *);
void CVoiceBanMgr_Term(CVoiceBanMgr *self); void CVoiceBanMgr_Construct(CVoiceBanMgr *self);

static int SamePlayerID(const char *a, const char *b)
{
    int i;

    for (i = 0; i < 16; i++)
        if (a[i] != b[i])
            return FALSE;
    return TRUE;
}

/* 1DE080: HashPlayerID - hash a player ID to a byte */
byte HashPlayerID(const char *playerID)
{
    byte curHash = 0;
    int i;

    for (i = 0; i < 16; i++)
        curHash = (byte)(curHash + playerID[i]);
    return curHash;
}

/* 1DE0B0: CVoiceBanMgr_Destruct */
void CVoiceBanMgr_Destruct(CVoiceBanMgr *self) { CVoiceBanMgr_Term(self); }

/* 1DE380: CVoiceBanMgr_AddBannedPlayer */
BannedPlayer *CVoiceBanMgr_AddBannedPlayer(CVoiceBanMgr *self, const char *playerID)
{
    BannedPlayer *pNew = malloc(sizeof(BannedPlayer)), *head;

    if (!pNew)
        return NULL;
    head = &self->m_PlayerHash[HashPlayerID(playerID)];
    memcpy(pNew->m_PlayerID, playerID, 16);
    pNew->m_pNext = head;
    pNew->m_pPrev = head->m_pPrev;
    pNew->m_pPrev->m_pNext = pNew->m_pNext->m_pPrev = pNew;
    return pNew;
}

/* 1DE0C0: CVoiceBanMgr_Init */
bool_t CVoiceBanMgr_Init(CVoiceBanMgr *self, const char *pGameDir)
{
    char filename[512];
    void *fp;

    CVoiceBanMgr_Term(self);
    Q_snprintf(filename, sizeof(filename), "%s/%s", pGameDir, g_pBanMgrFilename);
    fp = fopen(filename, "rb");                  /* load in the squelch file */
    if (fp) {
        int version;

        fread(&version, 1, sizeof(version), fp);
        if (version == BANMGR_FILEVERSION) {
            int i, nIDs;

            fseek(fp, 0, 2);
            nIDs = (unsigned)(ftell(fp) - 4) / 16;
            fseek(fp, 4, 0);
            for (i = 0; i < nIDs; i++) {
                char playerID[16];

                fread(playerID, 1, 16, fp);
                CVoiceBanMgr_AddBannedPlayer(self, playerID);
            }
        }
        fclose(fp);
    }
    return TRUE;
}

/* 1DE1B0: CVoiceBanMgr_Term */
void CVoiceBanMgr_Term(CVoiceBanMgr *self)
{
    int i;

    for (i = 0; i < VOICE_BAN_HASH_SIZE; i++) {  /* free all the player structures */
        BannedPlayer *pListHead = &self->m_PlayerHash[i], *pCur, *pNext;

        for (pCur = pListHead->m_pNext; pCur != pListHead; pCur = pNext) {
            pNext = pCur->m_pNext;
            free(pCur);
        }
    }
    CVoiceBanMgr_Construct(self);
}

/* 1DE1F0: CVoiceBanMgr_SaveState */
void CVoiceBanMgr_SaveState(CVoiceBanMgr *self, const char *pGameDir)
{
    char filename[512];                          /* save the file out */
    void *fp;

    Q_snprintf(filename, sizeof(filename), "%s/%s", pGameDir, g_pBanMgrFilename);
    fp = fopen(filename, "wb");
    if (fp) {
        int version = BANMGR_FILEVERSION, i;

        fwrite(&version, 1, sizeof(version), fp);
        for (i = 0; i < VOICE_BAN_HASH_SIZE; i++) {
            BannedPlayer *pListHead = &self->m_PlayerHash[i], *pCur;

            for (pCur = pListHead->m_pNext; pCur != pListHead; pCur = pCur->m_pNext)
                fwrite(pCur->m_PlayerID, 1, 16, fp);
        }
        fclose(fp);
    }
}

/* 1DE2B0: CVoiceBanMgr_ForEachBannedPlayer */
void CVoiceBanMgr_ForEachBannedPlayer(CVoiceBanMgr *self, void (*callback)(char id[16]))
{
    int i;

    for (i = 0; i < VOICE_BAN_HASH_SIZE; i++) {
        BannedPlayer *pListHead = &self->m_PlayerHash[i], *pCur;

        for (pCur = pListHead->m_pNext; pCur != pListHead; pCur = pCur->m_pNext)
            callback(pCur->m_PlayerID);
    }
}

/* 1DE2E0: CVoiceBanMgr_Construct - Clear: tie off the hash table entries */
void CVoiceBanMgr_Construct(CVoiceBanMgr *self)
{
    int i;

    for (i = 0; i < VOICE_BAN_HASH_SIZE; i++)
        self->m_PlayerHash[i].m_pNext = self->m_PlayerHash[i].m_pPrev = &self->m_PlayerHash[i];
}

/* 1DE320: CVoiceBanMgr_GetPlayerBan */
BannedPlayer *CVoiceBanMgr_GetPlayerBan(CVoiceBanMgr *self, const char *playerID)
{
    BannedPlayer *pListHead = &self->m_PlayerHash[HashPlayerID(playerID)], *pCur;

    for (pCur = pListHead->m_pNext; pCur != pListHead; pCur = pCur->m_pNext)
        if (SamePlayerID(playerID, pCur->m_PlayerID))
            return pCur;
    return NULL;
}
