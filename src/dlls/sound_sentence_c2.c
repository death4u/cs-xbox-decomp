/* sound_sentence_c2.c - sentence groups, game sounds and the sounds of textures that are hit (decompiled from default.xbe; ReGameDLL sound.cpp) */
#include "gamerules_c2.h"

enum { CSENTENCEG_MAX = 200, CVOXFILESENTENCEMAX = 1536, CBSENTENCENAME_MAX = 16, CSENTENCE_LRU_MAX = 32, CTEXTURESMAX = 512, CBTEXTURENAMEMAX = 13, PITCH_NORM = 100 };
GLOBAL(int, fSentencesInit);                                                   /* 552AF8 */
GLOBAL(int, gcallsentences);                                                   /* 552AFC */
GLOBAL(char, gszallsentencenames[CVOXFILESENTENCEMAX][CBSENTENCENAME_MAX]);    /* 539D20 */
GLOBAL(SENTENCEG, rgsentenceg[CSENTENCEG_MAX]);                                /* 53FD20: the groups in use come first, the rest have count 0 */
GLOBAL(int, fTextureTypeInit);                                                 /* 552B00 */
GLOBAL(int, gcTextures);                                                       /* 552B04 */
GLOBAL(char, grgszTextureName[CTEXTURESMAX][CBTEXTURENAMEMAX]);                /* 538120: texture names */
GLOBAL(char, grgchTextureType[CTEXTURESMAX]);                                  /* 539B20: parallel array of texture types */
GLOBAL(int, g_bEngineBusy);                                                    /* 5EF7C4: set by the engine; no sounds then */
char *_itoa(int, char *, int);
int FClassnameIs(entvars_t *pev, const char *name);
int isalpha(int);
static inline int IsDigit(char c) { return c >= '0' && c <= '9'; }
int isspace(int);
int toupper(int);
int strnicmp(const char *, const char *, unsigned);

/* 152110: USENTENCEG_InitLRU (randomize list of sentence name indices) */
void USENTENCEG_InitLRU(unsigned char *plru, int count)
{
    if (!fSentencesInit) return;
    if (count > CSENTENCE_LRU_MAX) count = CSENTENCE_LRU_MAX;
    for (int i = 0; i < count; i++) plru[i] = i;
    /* randomize array */
    for (int i = 0; i < count * 4; i++) {
        int j = g_engfuncs.pfnRandomLong(0, count - 1);
        int k = g_engfuncs.pfnRandomLong(0, count - 1);
        unsigned char temp = plru[j];
        plru[j] = plru[k];
        plru[k] = temp;
    }
}

/* "!" + group name + number */
static void SentenceName(char *szfound, const char *szgroupname, int number)
{
    char sznum[8];
    strcpy_(szfound, "!");
    strcat_(szfound, szgroupname);
    strcat_(szfound, _itoa(number, sznum, 10));
}

/* 152180: USENTENCEG_PickSequential (ignore lru.  pick next sentence from sentence group.  Go in order until we hit the last sentence, then repeat list if
 * freset is true.  If freset is false, then repeat last sentence.  ipick is passed in as the requested sentence ordinal.  ipick 'next' is returned.  return
 * of -1 indicates an error) */
int USENTENCEG_PickSequential(int isentenceg, char *szfound, int ipick, BOOL freset)
{
    if (!fSentencesInit || isentenceg < 0) return -1;
    const char *szgroupname = rgsentenceg[isentenceg].szgroupname;
    int count = (unsigned char)rgsentenceg[isentenceg].count;
    if (count == 0) return -1;
    if (ipick >= count) ipick = count - 1;
    SentenceName(szfound, szgroupname, ipick);
    if (ipick >= count) return freset ? 0 : count;   /* reset at end of list; never true here, as in Half-Life */
    return ipick + 1;
}

/* 152290: USENTENCEG_Pick (pick a random sentence from rootname0 to rootnameX.  picks from the rgsentenceg[isentenceg] least recently used, modifies lru
 * array.  returns the sentencename.  note, lru must be seeded with 0-n randomized sentence numbers, with the rest of the lru filled with -1.  The first integer
 * in the lru is actually the size of the list.  Returns ipick, the ordinal of the picked sentence within the group) */
int USENTENCEG_Pick(int isentenceg, char *szfound)
{
    if (!fSentencesInit || isentenceg < 0) return -1;
    unsigned char count = rgsentenceg[isentenceg].count, *plru = rgsentenceg[isentenceg].rgblru;
    for (;;) {
        for (unsigned char i = 0; i < count; i++)
            if (plru[i] != 0xFF) {
                unsigned char ipick = plru[i];
                plru[i] = 0xFF;
                SentenceName(szfound, rgsentenceg[isentenceg].szgroupname, ipick);
                return ipick;
            }
        USENTENCEG_InitLRU(plru, count);
    }
}

/* 152390: SENTENCEG_GetIndex (given sentence group rootname (name without number suffix), get sentence group index (isentenceg).  Returns -1 if no such name) */
int SENTENCEG_GetIndex(const char *szgroupname)
{
    if (!fSentencesInit || !szgroupname) return -1;
    /* search rgsentenceg for match on szgroupname */
    for (int i = 0; rgsentenceg[i].count; i++)
        if (!strcmp_(szgroupname, rgsentenceg[i].szgroupname)) return i;
    return -1;
}

/* 152410: SENTENCEG_PlayRndI (given sentence group index, play random sentence for given entity.  returns ipick - which sentence was picked to play from the
 * group.  Ipick is only needed if you plan on stopping the sound before playback is done) */
int SENTENCEG_PlayRndI(edict_t *entity, int isentenceg, float volume, float attenuation, int flags, int pitch)
{
    char name[64];
    if (!fSentencesInit) return -1;
    name[0] = 0;
    int ipick = USENTENCEG_Pick(isentenceg, name);
    if (ipick > 0) EMIT_SOUND_DYN(name, entity, CHAN_VOICE, volume, attenuation, flags, pitch);
    return ipick;
}

/* 152480: SENTENCEG_PlayRndSz (same as above, but takes sentence group name instead of number) */
int SENTENCEG_PlayRndSz(edict_t *entity, const char *szgroupname, float volume, float attenuation, int flags, int pitch)
{
    char name[64];
    if (!fSentencesInit) return -1;
    name[0] = 0;
    int isentenceg = SENTENCEG_GetIndex(szgroupname);
    if (isentenceg < 0) {
        g_engfuncs.pfnAlertMessage(AT_CONSOLE, "No such sentence group %s\n", szgroupname);
        return -1;
    }
    int ipick = USENTENCEG_Pick(isentenceg, name);
    if (ipick >= 0 && name[0]) EMIT_SOUND_DYN(name, entity, CHAN_VOICE, volume, attenuation, flags, pitch);
    return ipick;
}

/* 152520: SENTENCEG_PlaySequentialSz (play sentences in sequential order from sentence group.  Reset after last sentence) */
int SENTENCEG_PlaySequentialSz(edict_t *entity, const char *szgroupname, float volume, float attenuation, int flags, int pitch, int ipick, BOOL freset)
{
    char name[64];
    if (!fSentencesInit) return -1;
    name[0] = 0;
    int isentenceg = SENTENCEG_GetIndex(szgroupname);
    if (isentenceg < 0) return -1;
    int ipicknext = USENTENCEG_PickSequential(isentenceg, name, ipick, freset);
    if (ipicknext >= 0 && name[0]) EMIT_SOUND_DYN(name, entity, CHAN_VOICE, volume, attenuation, flags, pitch);
    return ipicknext;
}

/* 1525B0: SENTENCEG_Init (open sentences.txt, scan for groups, build rgsentenceg.  Should be called from world spawn, only works on the first call and is
 * ignored subsequently) */
void SENTENCEG_Init(void)
{
    char buffer[512], szgroup[64];
    int fileSize, filePos = 0;
    int isentencegs = -1;
    if (fSentencesInit) return;
    memset(gszallsentencenames, 0, sizeof(gszallsentencenames));
    gcallsentences = 0;
    memset(rgsentenceg, 0, sizeof(rgsentenceg));
    memset(buffer, 0, sizeof(buffer));
    memset(szgroup, 0, sizeof(szgroup));
    byte *pMemFile = g_engfuncs.pfnLoadFileForMe("sound/sentences.txt", &fileSize);
    if (!pMemFile) return;
    /* for each line in the file... */
    while (memfgets_dll(pMemFile, fileSize, &filePos, buffer, 511)) {
        /* skip whitespace */
        int i = 0;
        while (buffer[i] && buffer[i] == ' ') i++;
        if (!buffer[i] || buffer[i] == '/' || !isalpha(buffer[i])) continue;
        /* get sentence name */
        int j = i;
        while (buffer[j] && buffer[j] != ' ') j++;
        if (!buffer[j]) continue;
        if (gcallsentences > CVOXFILESENTENCEMAX) {
            g_engfuncs.pfnAlertMessage(AT_ERROR, "Too many sentences in sentences.txt!\n");
            break;
        }
        /* null-terminate name and save in sentences array */
        buffer[j] = 0;
        const char *pString = buffer + i;
        if (strlen_(pString) >= CBSENTENCENAME_MAX) g_engfuncs.pfnAlertMessage(AT_WARNING, "Sentence %s longer than %d letters\n", pString, CBSENTENCENAME_MAX - 1);
        strcpy_(gszallsentencenames[gcallsentences++], pString);
        j--;
        if (j <= i || !IsDigit(buffer[j])) continue;
        /* cut out suffix numbers */
        while (j > i && IsDigit(buffer[j])) j--;
        if (j <= i) continue;
        buffer[j + 1] = 0;
        /* if new name doesn't match previous group name, make a new group */
        if (strcmp_(szgroup, &buffer[i])) {
            /* name doesn't match with prev name, copy name into group, init count to 1 */
            isentencegs++;
            if (isentencegs >= CSENTENCEG_MAX) {
                g_engfuncs.pfnAlertMessage(AT_ERROR, "Too many sentence groups in sentences.txt!\n");
                break;
            }
            strcpy_(rgsentenceg[isentencegs].szgroupname, &buffer[i]);
            rgsentenceg[isentencegs].count = 1;
            strcpy_(szgroup, &buffer[i]);
        } else if (isentencegs >= 0)
            rgsentenceg[isentencegs].count++;   /* name matches with previous, increment group count */
    }
    g_engfuncs.pfnFreeFile(pMemFile);
    fSentencesInit = TRUE;
    /* init lru lists */
    for (int i = 0; i < CSENTENCEG_MAX && rgsentenceg[i].count; i++) USENTENCEG_InitLRU(rgsentenceg[i].rgblru, rgsentenceg[i].count);
}

/* 1528B0: SENTENCEG_Lookup (convert sentence (sample) name to !sentencenum, return !sentencenum) */
int SENTENCEG_Lookup(const char *sample, char *sentencenum)
{
    char sznum[8];
    /* this is a sentence name; lookup sentence number and give to engine as string */
    for (int i = 0; i < gcallsentences; i++)
        if (!stricmp(gszallsentencenames[i], sample + 1)) {
            if (sentencenum) {
                strcpy_(sentencenum, "!");
                strcat_(sentencenum, _itoa(i, sznum, 10));
            }
            return i;
        }
    /* sentence name not found! */
    return -1;
}

/* 152960: EMIT_SOUND_DYN (play a sound; a sample that starts with '!' is a sentence name) */
void EMIT_SOUND_DYN(const char *sample, edict_t *entity, int channel, float volume, float attenuation, int flags, int pitch)
{
    char name[32];
    if (g_fClientSide || g_bEngineBusy) return;
    if (sample && *sample == '!') {
        if (SENTENCEG_Lookup(sample, name) >= 0) g_engfuncs.pfnEmitSound(entity, channel, name, volume, attenuation, flags, pitch);
        else g_engfuncs.pfnAlertMessage(AT_AICONSOLE, "Unable to find %s in sentences.txt\n", sample);
    } else
        g_engfuncs.pfnEmitSound(entity, channel, sample, volume, attenuation, flags, pitch);
}

/* the suit's volume, and a pitch that varies in half of the cases */
static float SuitSound(int *pitch)
{
    float fvol = g_engfuncs.pfnCVarGetFloat("suitvolume");
    *pitch = PITCH_NORM;
    if (g_engfuncs.pfnRandomLong(0, 1)) *pitch = g_engfuncs.pfnRandomLong(0, 6) + 98;
    return fvol;
}

/* 152A00: EMIT_SOUND_SUIT (play a specific sentence over the HEV suit speaker - just pass player entity, and !sentencename) */
void EMIT_SOUND_SUIT(edict_t *entity, const char *sample)
{
    int pitch;
    float fvol = SuitSound(&pitch);
    if (fvol > 0.05) EMIT_SOUND_DYN(sample, entity, CHAN_STATIC, fvol, 0.8f, 0, pitch);
}

/* 152A70: EMIT_GROUPID_SUIT (play a sentence, randomly selected from the passed in group id, over the HEV suit speaker) */
void EMIT_GROUPID_SUIT(edict_t *entity, int isentenceg)
{
    int pitch;
    float fvol = SuitSound(&pitch);
    if (fvol > 0.05) SENTENCEG_PlayRndI(entity, isentenceg, fvol, 0.8f, 0, pitch);
}

/* 152AE0: memfgets_dll (reads a line of a file in memory; NULL at its end) */
char *memfgets_dll(byte *pMemFile, int fileSize, int *filePos, char *pBuffer, int bufferSize)
{
    if (!pMemFile || !pBuffer) return NULL;
    int start = *filePos, last = fileSize, i;
    if (start >= fileSize) return NULL;
    /* fgets always NULL terminates, so only read bufferSize-1 characters */
    if (last - start > bufferSize - 1) last = start + bufferSize - 1;
    BOOL bStop = FALSE;
    /* stop at the next newline (inclusive) or end of buffer */
    for (i = start; i < last && !bStop; i++)
        if (pMemFile[i] == '\n') bStop = TRUE;
    /* if we actually advanced the pointer, copy it over */
    if (i == start) return NULL;
    int size = i - start;
    memcpy(pBuffer, pMemFile + start, size);
    if (size < bufferSize) pBuffer[size] = 0;
    *filePos = i;
    return pBuffer;
}

/* 152B80: TEXTURETYPE_Init (open materials.txt, get size, alloc space, save in array.  Only works first time called, ignored on subsequent calls) */
void TEXTURETYPE_Init(void)
{
    char buffer[512];
    int fileSize = 0, filePos = 0;
    if (fTextureTypeInit) return;
    memset(grgszTextureName, 0, sizeof(grgszTextureName));
    memset(grgchTextureType, 0, sizeof(grgchTextureType));
    gcTextures = 0;
    memset(buffer, 0, sizeof(buffer));
    byte *pMemFile = g_engfuncs.pfnLoadFileForMe("sound/materials.txt", &fileSize);
    if (!pMemFile) return;
    /* for each line in the file... */
    while (memfgets_dll(pMemFile, fileSize, &filePos, buffer, 511) && gcTextures < CTEXTURESMAX) {
        /* skip whitespace */
        int i = 0;
        while (buffer[i] && isspace(buffer[i])) i++;
        if (!buffer[i]) continue;
        /* skip comment lines */
        if (buffer[i] == '/' || !isalpha(buffer[i])) continue;
        /* get texture type */
        grgchTextureType[gcTextures] = toupper(buffer[i++]);
        /* skip whitespace */
        while (buffer[i] && isspace(buffer[i])) i++;
        if (!buffer[i]) continue;
        /* get sentence name */
        int j = i;
        while (buffer[j] && !isspace(buffer[j])) j++;
        if (!buffer[j]) continue;
        /* null-terminate name and save in sentences array */
        if (j > CBTEXTURENAMEMAX - 1 + i) j = CBTEXTURENAMEMAX - 1 + i;
        buffer[j] = 0;
        strcpy_(grgszTextureName[gcTextures++], &buffer[i]);
    }
    g_engfuncs.pfnFreeFile(pMemFile);
    fTextureTypeInit = TRUE;
}

/* 152D90: TEXTURETYPE_Find (given texture name, find texture type; if not found, return type 'concrete') */
byte TEXTURETYPE_Find(const char *name)
{
    for (int i = 0; i < gcTextures; i++)
        if (!strnicmp(name, grgszTextureName[i], CBTEXTURENAMEMAX - 1)) return grgchTextureType[i];
    return 'C';
}

/* 152DD0: TEXTURETYPE_PlaySound (play a strike sound based on the texture that was hit by the attack traceline.  VecSrc/VecEnd are the original traceline
 * endpoints used by the attacker, iBulletType is the type of bullet that hit the texture.  returns volume of strike instrument (crowbar) to play) */
float TEXTURETYPE_PlaySound(TraceResult *ptr, float srcx, float srcy, float srcz, float endx, float endy, float endz, int iBulletType)
{
    enum { BULLET_PLAYER_CROWBAR = 5 };
    char chTextureType = 0;
    float fvol, fvolbar, fattn = 0.8f;
    const char *rgsz[4];
    int cnt;
    if (!V_CHalfLifeMultiplay_PlayTextureSounds(g_pGameRules)) return 0;
    /* hit the world, try to play sound based on texture material type */
    CBaseEntity *pEntity = CBaseEntity_InstanceEdict(ptr->pHit);
    if (pEntity && V_CBaseEntity_Classify(pEntity) != CLASS_NONE && V_CBaseEntity_Classify(pEntity) != CLASS_MACHINE) chTextureType = 'F';   /* hit body */
    else {
        float rgfl1[3] = { srcx, srcy, srcz }, rgfl2[3] = { endx, endy, endz };
        /* get texture from entity or world (world is ent(0)) */
        const char *pTextureName = g_engfuncs.pfnTraceTexture(pEntity ? ENT(pEntity->pev) : g_engfuncs.pfnPEntityOfEntOffset(0), rgfl1, rgfl2);
        if (pTextureName) {
            char szbuffer[64];
            /* strip leading '-0' or '+0~' or '{' or '!' */
            if (*pTextureName == '-' || *pTextureName == '+') pTextureName += 2;
            if (*pTextureName == '{' || *pTextureName == '!' || *pTextureName == '~' || *pTextureName == ' ') pTextureName++;
            strcpy_(szbuffer, pTextureName);
            szbuffer[CBTEXTURENAMEMAX - 1] = 0;
            /* get texture type */
            chTextureType = TEXTURETYPE_Find(szbuffer);
        }
    }
    switch (chTextureType) {
    default:   /* concrete */
        fvol = 0.9f; fvolbar = 0.6f; rgsz[0] = "player/pl_step1.wav"; rgsz[1] = "player/pl_step2.wav"; cnt = 2;
        break;
    case 'M':   /* metal */
        fvol = 0.9f; fvolbar = 0.3f; rgsz[0] = "player/pl_metal1.wav"; rgsz[1] = "player/pl_metal2.wav"; cnt = 2;
        break;
    case 'D':   /* dirt */
        fvol = 0.9f; fvolbar = 0.1f; rgsz[0] = "player/pl_dirt1.wav"; rgsz[1] = "player/pl_dirt2.wav"; rgsz[2] = "player/pl_dirt3.wav"; cnt = 3;
        break;
    case 'V':   /* vent */
        fvol = 0.5f; fvolbar = 0.3f; rgsz[0] = "player/pl_duct1.wav"; rgsz[1] = "player/pl_duct1.wav"; cnt = 2;
        break;
    case 'G':   /* grate */
        fvol = 0.9f; fvolbar = 0.5f; rgsz[0] = "player/pl_grate1.wav"; rgsz[1] = "player/pl_grate4.wav"; cnt = 2;
        break;
    case 'T':   /* tile */
        fvol = 0.8f; fvolbar = 0.2f; rgsz[0] = "player/pl_tile1.wav"; rgsz[1] = "player/pl_tile3.wav"; rgsz[2] = "player/pl_tile2.wav"; rgsz[3] = "player/pl_tile4.wav"; cnt = 4;
        break;
    case 'S':   /* slosh */
        fvol = 0.9f; fvolbar = 0; rgsz[0] = "player/pl_slosh1.wav"; rgsz[1] = "player/pl_slosh3.wav"; rgsz[2] = "player/pl_slosh2.wav"; rgsz[3] = "player/pl_slosh4.wav"; cnt = 4;
        break;
    case 'N':   /* snow */
        fvol = 0.7f; fvolbar = 0.4f; rgsz[0] = "debris/pl_snow1.wav"; rgsz[1] = "debris/pl_snow2.wav"; rgsz[2] = "debris/pl_snow3.wav"; rgsz[3] = "debris/pl_snow4.wav"; cnt = 4;
        break;
    case 'W':   /* wood */
        fvol = 0.9f; fvolbar = 0.2f; rgsz[0] = "debris/wood1.wav"; rgsz[1] = "debris/wood2.wav"; rgsz[2] = "debris/wood3.wav"; cnt = 3;
        break;
    case 'Y':   /* glass */
    case 'P':   /* computer */
        fvol = 0.8f; fvolbar = 0.2f; rgsz[0] = "debris/glass1.wav"; rgsz[1] = "debris/glass2.wav"; rgsz[2] = "debris/glass3.wav"; cnt = 3;
        break;
    case 'F':   /* flesh */
        if (iBulletType == BULLET_PLAYER_CROWBAR) return 0;   /* crowbar already makes this sound */
        fvol = 1; fvolbar = 0.2f; rgsz[0] = "weapons/bullet_hit1.wav"; rgsz[1] = "weapons/bullet_hit2.wav"; fattn = 1; cnt = 2;
        break;
    }
    if (pEntity && FClassnameIs(pEntity->pev, "func_breakable")) {   /* did we hit a breakable? drop volumes, the object will already play a damaged sound */
        fvol = fvol * (2.0 / 3.0);
        fvolbar = fvolbar * 0.5;
    } else if (chTextureType == 'P' && ptr->flFraction != 1.0 && g_engfuncs.pfnRandomLong(0, 1)) {   /* play random spark if computer */
        UTIL_Sparks(ptr->vecEndPos);
        float flVolume = g_engfuncs.pfnRandomFloat(0.7f, 1);   /* random volume range */
        switch (g_engfuncs.pfnRandomLong(0, 1)) {
        case 0: UTIL_EmitAmbientSound(g_engfuncs.pfnPEntityOfEntOffset(0), ptr->vecEndPos, "buttons/spark5.wav", flVolume, 0.8f, 0, 100); break;
        case 1: UTIL_EmitAmbientSound(g_engfuncs.pfnPEntityOfEntOffset(0), ptr->vecEndPos, "buttons/spark6.wav", flVolume, 0.8f, 0, 100); break;
        }
    }
    /* play material hit sound */
    edict_t *world = g_engfuncs.pfnPEntityOfEntOffset(0);
    int pitch = 96 + g_engfuncs.pfnRandomLong(0, 0xF);
    UTIL_EmitAmbientSound(world, ptr->vecEndPos, rgsz[g_engfuncs.pfnRandomLong(0, cnt - 1)], fvol, fattn, 0, pitch);
    return fvolbar;
}
