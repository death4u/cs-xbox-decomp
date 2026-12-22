/* sound_sentence_c2.c - sentence groups of the game DLL (decompiled from default.xbe; ReGameDLL sound.cpp) */
#include "cbase_c2.h"

GLOBAL(int, fSentencesInit);   /* 552AF8 */
int SENTENCEG_GetIndex(const char *szgroupname);
int USENTENCEG_Pick(int isentenceg, char *szfound);
void EMIT_SOUND_DYN(const char *sample, edict_t *entity, int channel, float volume, float attenuation, int flags, int pitch);

/* 152480: SENTENCEG_PlayRndSz */
int SENTENCEG_PlayRndSz(edict_t *entity, const char *szgroupname, float volume, float attenuation, int flags, int pitch)
{
    char name[64];
    if (!fSentencesInit) return -1;
    name[0] = 0;
    int isentenceg = SENTENCEG_GetIndex(szgroupname);
    if (isentenceg < 0) {
        g_engfuncs.pfnAlertMessage(1, "No such sentence group %s\n", szgroupname);
        return -1;
    }
    int ipick = USENTENCEG_Pick(isentenceg, name);
    if (ipick >= 0 && name[0]) EMIT_SOUND_DYN(name, entity, 2, volume, attenuation, flags, pitch);
    return ipick;
}
