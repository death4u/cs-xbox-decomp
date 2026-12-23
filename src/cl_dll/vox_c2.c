/* vox_c2.c - VOX_*: sentences of recorded words, sound/sentences.txt (decompiled from default.xbe; GoldSrc vox.c).  A sentence is
 * "!NAME" or "#index"; its words may have parameters: "(p90 v50) alert, red(e80)" */
#include "sound_c2.h"
GLOBAL(char *, rgpszrawsentence[CVOXFILESENTENCEMAX]);             /* 5DF780: each a name, a 0 and the text */
GLOBAL(int, cszrawsentences);                                      /* 55205C */
GLOBAL(char *, rgpparseword[CVOXWORDMAX]);                         /* 5D8EC0 */
GLOBAL(voxword_t, rgrgvoxword[CVOXSENTENCES][CVOXWORDMAX]);        /* 5D8F40 */
GLOBAL(voxword_t, voxwordDefault);                                 /* 52725C */
GLOBAL(char, voxperiod[]);                                         /* 37B10C, "_period" */
GLOBAL(char, voxcomma[]);                                          /* 37B114, "_comma" */
typedef struct sentenceEntry_s { char *data; struct sentenceEntry_s *nextEntry; int isGlobal; unsigned index; } sentenceEntry_t;
sentenceEntry_t *SequenceGetSentenceByIndex(unsigned index);
void *COM_LoadFileForMe(const char *filename, int *length);
int isdigit(int); long atol(const char *);

/* 1013E0: VOX_ParseString - split the text into words, in place; the results are in rgpparseword */
void VOX_ParseString(char *psz)
{
    char **word = rgpparseword;
    char c;
    memset(rgpparseword, 0, sizeof(rgpparseword));
    if (!psz) return;
    *word++ = psz;
    while (word < &rgpparseword[CVOXWORDMAX]) {
        c = *psz;
        while (c && !(c == ' ' || c == '.' || c == ',' || c == '(')) c = *++psz;     /* the end of the word */
        if (c == '(') {                                                              /* with its parameters */
            do c = *++psz; while (c && c != ')');
            if (c) c = *++psz;
        }
        if (!c) return;
        /* a pause, except at the end of the line */
        if ((c == '.' || c == ',') && psz[1] != '\n' && psz[1] != '\r' && psz[1] != 0) {
            *word++ = c == '.' ? voxperiod : voxcomma;
            if (word >= &rgpparseword[CVOXWORDMAX]) return;
        }
        *psz = 0;
        do c = *++psz; while (c == ' ' || c == '.' || c == ',');
        if (!c) return;
        *word++ = psz;
    }
}

/* 101580: VOX_GetDirectory - copies the directory part of a sentence to szpath ("vox/" when it has none), returns the rest */
char *VOX_GetDirectory(char *szpath, char *psz)
{
    int c = 0, cb;
    char *p = psz + strlen_(psz) - 1;
    while (p > psz && *p != '/') p--, c++;
    if (*p != '/') {
        strcpy_(szpath, "vox/");
        return psz;
    }
    cb = strlen_(psz) - c;
    Q_memcpy(szpath, psz, cb);
    szpath[cb] = 0;
    return p + 1;
}

/* 101610: VOX_ParseWordParams - reads and cuts off "(v100 p95 s0 e100 t0)".  Returns 0 if the "word" was only parameters: they hold for
 * all following words */
int VOX_ParseWordParams(char *psz, voxword_t *pvoxword, int fFirst)
{
    char *pszsave = psz;
    char c, ct, number[8];
    unsigned i;
    int value;
    if (fFirst) {
        voxwordDefault.pitch = -1;
        voxwordDefault.volume = 100;
        voxwordDefault.start = 0;
        voxwordDefault.end = 100;
        voxwordDefault.fKeepCached = 0;
        voxwordDefault.timecompress = 0;
    }
    *pvoxword = voxwordDefault;
    if (psz[(int)strlen_(psz) - 1] != ')') return 1;
    while (*psz != '(' && *psz != ')') psz++;
    if (*psz == ')') return 0;       /* bogus */
    *psz = 0;
    ct = *++psz;
    for (;;) {
        while (ct && !(ct == 'v' || ct == 'p' || ct == 's' || ct == 'e' || ct == 't') && ct != ')') ct = *++psz;
        if (ct == ')') break;
        memset(number, 0, sizeof(number));
        c = *++psz;
        if (!isdigit(c)) break;
        for (i = 0; isdigit(c) && i < sizeof(number) - 1; i++) {
            number[i] = c;
            c = *++psz;
        }
        value = Q_atoi(number);
        switch (ct) {
        case 'v': pvoxword->volume = value; break;
        case 'p': pvoxword->pitch = value; break;
        case 's': pvoxword->start = value; break;
        case 'e': pvoxword->end = value; break;
        case 't': pvoxword->timecompress = value; break;
        }
        ct = c;
    }
    if (strlen_(pszsave) == 0) {
        voxwordDefault = *pvoxword;
        return 0;
    }
    return 1;
}

/* 101850: VOX_GetFreeSentence - a free row of rgrgvoxword, or -1 */
int VOX_GetFreeSentence(void)
{
    int i;
    for (i = 0; i < CVOXSENTENCES; i++)
        if (!rgrgvoxword[i][0].sfx) return i;
    return -1;
}

/* 1018B0: VOX_MakeSingleWordSentence - a sound with a changed pitch plays as a sentence of one word */
void VOX_MakeSingleWordSentence(channel_t *channel, int pitch)
{
    voxword_t word;
    int sentence = VOX_GetFreeSentence();
    if (sentence < 0) {
        channel->pitch = 100;
        channel->isentence = -1;
        return;
    }
    word.volume = 100;
    word.pitch = 100;
    word.start = 0;
    word.end = 100;
    word.cbtrim = 0;                 /* not initialised in the original */
    word.fKeepCached = 1;
    word.samplefrac = 0;
    word.timecompress = 0;
    word.sfx = channel->sfx;
    rgrgvoxword[sentence][0] = word;
    rgrgvoxword[sentence][1].sfx = NULL;
    channel->isentence = sentence;
    channel->iword = 0;
    channel->pitch = pitch;
}

/* 101930: VOX_LoadSound - the Xbox version starts every word of the sentence at once and returns nothing to mix */
sfxcache_t *VOX_LoadSound(const char *sentence, channel_t *channel, int positional)
{
    voxword_t words[CVOXWORDMAX];
    char buffer[512], szpath[32], pathbuffer[64];
    char *psz;
    int i, cword;
    if (!sentence) return NULL;
    memset(words, 0, sizeof(words));
    memset(buffer, 0, sizeof(buffer));
    psz = VOX_LookupString(sentence, NULL);
    if (!psz) return NULL;
    psz = VOX_GetDirectory(szpath, psz);
    if (strlen_(psz) > sizeof(buffer) - 1) return NULL;
    Q_strncpy_(buffer, psz, sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = 0;
    VOX_ParseString(buffer);
    for (i = cword = 0; rgpparseword[i]; i++) {
        if (!VOX_ParseWordParams(rgpparseword[i], &words[cword], i == 0)) continue;
        _snprintf(pathbuffer, sizeof(pathbuffer), "%s%s.wav", szpath, rgpparseword[i]);
        pathbuffer[sizeof(pathbuffer) - 1] = 0;      /* missing in the original: a longer name ran on into szpath */
        if (positional) S_Play3D(pathbuffer, channel->origin, channel->master_vol);
        else S_Play2D(pathbuffer, TRUE);
        words[cword].sfx = S_FindName(pathbuffer, &words[cword].fKeepCached);
        cword++;
    }
    return NULL;
}

/* 101C20: VOX_Shutdown */
void VOX_Shutdown(void)
{
    int i;
    for (i = 0; i < cszrawsentences; i++) free(rgpszrawsentence[i]);
    cszrawsentences = 0;
}

/* 101AE0: VOX_ReadSentenceFile */
void VOX_ReadSentenceFile(void)
{
    int length, count = 0;
    char *buffer, *p, *last, *name, *value = NULL;
    VOX_Shutdown();
    buffer = COM_LoadFileForMe("sound/sentences.txt", &length);
    if (!buffer) return;
    last = buffer + length;
    for (p = buffer; p < last && count < CVOXFILESENTENCEMAX; ) {
        name = NULL;
        do {
            if (*p != '\n' && *p != '\r' && *p != '\t' && *p != ' ') break;
            p++;
        } while (p < last);
        if (*p != '/') {                 /* not a comment */
            name = p;
            while (p < last && *p != ' ') p++;
            if (p < last) *p++ = 0;
            value = p;
        }
        while (p < last && *p != '\n' && *p != '\r') p++;
        if (p < last) *p++ = 0;
        if (name) {
            unsigned size = strlen_(name) + strlen_(value) + 2;
            rgpszrawsentence[count] = malloc(size);
            memcpy(rgpszrawsentence[count], name, size);
            count++;
        }
    }
    cszrawsentences = count;
    free(buffer);
}

/* 101C60: VOX_LookupString - the text of a sentence by name, or "#index" for one of the sequence files */
char *VOX_LookupString(const char *name, int *sentenceIndex)
{
    int i;
    if (name[0] == '#') {
        sentenceEntry_t *sentence = SequenceGetSentenceByIndex(atol(name + 1));
        if (sentence) return sentence->data;
    }
    for (i = 0; i < cszrawsentences; i++) {
        if (Q_strcasecmp_(name, rgpszrawsentence[i]) == 0) {
            char *p;
            if (sentenceIndex) *sentenceIndex = i;
            p = rgpszrawsentence[i];
            p += strlen_(p) + 1;
            while (*p == ' ' || *p == '\t') p++;
            return p;
        }
    }
    return NULL;
}
