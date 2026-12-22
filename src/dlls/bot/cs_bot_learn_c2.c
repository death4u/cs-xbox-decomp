/* cs_bot_learn_c2.c - analysis of a new navigation mesh, spread over many updates (decompiled from default.xbe; ReGameDLL cs_bot_learn.cpp) */
#include "cs_bot_c2.h"
GLOBAL(int, drawProgressMeter_last);              /* 3A4CA8 */
GLOBAL(int, navAreaCount);                        /* 552B70 */
GLOBAL(int, currentIndex);                        /* 552B74 */
typedef struct { CNavArea **begin, **end, **cap; } AreaVector;
GLOBAL(AreaVector, goodSizedAreaList);            /* 562360 */
GLOBAL(char, s_navFilename[256]);                 /* 5BE5A0 */
int sprintf(char *, const char *, ...);
void free(void *);
enum { NUM_CHEAP_AREAS = 32 };

static inline int NavAreaCount(void) { return TheNavAreaListBegin ? TheNavAreaListEnd - TheNavAreaListBegin : 0; }

/* 187990: FindMinimumCostArea_FarAway - one of the 32 larger areas farthest from the position */
CNavArea *FindMinimumCostArea_FarAway(FarAwayFromPositionFunctor *costFunc)
{
    struct { CNavArea *area; float cost; } cheapAreaSet[NUM_CHEAP_AREAS];
    int cheapAreaSetCount = 0;
    for (CNavArea *area = TheNavAreaListBegin; area != TheNavAreaListEnd; area++) {
        if (area->m_hi[0] - area->m_lo[0] < 150.0f || area->m_hi[1] - area->m_lo[1] < 150.0f) continue;
        xreal cost = 1.0f / Distance(costFunc->pos, area->m_center);
        if (cheapAreaSetCount < NUM_CHEAP_AREAS) {
            cheapAreaSet[cheapAreaSetCount].area = area;
            cheapAreaSet[cheapAreaSetCount++].cost = cost;
        } else {
            /* replace the most expensive one */
            int expensive = 0;
            for (int i = 1; i < NUM_CHEAP_AREAS; i++)
                if (cheapAreaSet[i].cost > cheapAreaSet[expensive].cost) expensive = i;
            if (cheapAreaSet[expensive].cost > cost) {
                cheapAreaSet[expensive].area = area;
                cheapAreaSet[expensive].cost = cost;
            }
        }
    }
    if (cheapAreaSetCount) return cheapAreaSet[g_engfuncs.pfnRandomLong(0, cheapAreaSetCount - 1)].area;

    /* only small ones: any */
    int which = g_engfuncs.pfnRandomLong(0, NavAreaCount() - 1);
    CNavArea *area;
    for (area = TheNavAreaListBegin; area != TheNavAreaListEnd; area++)
        if (which-- == 0) break;
    return area;
}

/* 187C60: drawProgressMeter - "[####____]" for the hud (the Xbox version does not print it) */
void drawProgressMeter(const char *title, float progress)
{
    enum { MAX_WIDTH = 40 };
    char buffer[256], *p = buffer;
    int cursor = progress * (MAX_WIDTH - 1);
    if (cursor == drawProgressMeter_last) return;
    drawProgressMeter_last = cursor;
    if (title) {
        for (const char *c = title; *c; c++) *p++ = *c;
        *p++ = '\n';
    }
    *p++ = '[';
    for (int i = 0; i < MAX_WIDTH; i++) *p++ = i < cursor ? '#' : '_';
    *p++ = ']';
    *p = '\0';
}

/* 187CF0: CCSBot_StartAnalyzeAlphaProcess */
void CCSBot_StartAnalyzeAlphaProcess(CCSBot *self)
{
    self->m_processMode = PROCESS_ANALYZE_ALPHA;
    self->m_analyzeIter = TheNavAreaListBegin;
    navAreaCount = NavAreaCount();
    currentIndex = 0;
    DestroyHidingSpots();
    ApproachAreaAnalysisPrep();
    drawProgressMeter("Analyzing...", 0);
}

/* 187D60: CCSBot_UpdateAnalyzeAlphaProcess - hiding spots and approach areas, half a second at a time */
void CCSBot_UpdateAnalyzeAlphaProcess(CCSBot *self)
{
    float startTime = g_engfuncs.pfnTime();
    while ((xreal)g_engfuncs.pfnTime() - startTime < 0.5f) {
        CNavArea *area = self->m_analyzeIter;
        currentIndex++;
        if (area == TheNavAreaListEnd) {
            drawProgressMeter("Analyzing...", 0.5f);
            if (goodSizedAreaList.begin) free(goodSizedAreaList.begin);
            goodSizedAreaList.begin = goodSizedAreaList.end = goodSizedAreaList.cap = NULL;
            CCSBot_StartAnalyzeBetaProcess(self);
            return;
        }
        CNavArea_ComputeHidingSpots(area);
        CNavArea_ComputeApproachAreas(area);
        self->m_analyzeIter++;
    }
    drawProgressMeter("Analyzing...", (xreal)currentIndex / navAreaCount * 0.5f);
}

/* 187E40: CCSBot_StartAnalyzeBetaProcess */
void CCSBot_StartAnalyzeBetaProcess(CCSBot *self)
{
    self->m_processMode = PROCESS_ANALYZE_BETA;
    self->m_analyzeIter = TheNavAreaListBegin;
    currentIndex = 0;
    navAreaCount = NavAreaCount();
}

/* 187E90: CCSBot_UpdateAnalyzeBetaProcess - spot encounters and sniper spots */
void CCSBot_UpdateAnalyzeBetaProcess(CCSBot *self)
{
    float startTime = g_engfuncs.pfnTime();
    while ((xreal)g_engfuncs.pfnTime() - startTime < 0.5f) {
        CNavArea *area = self->m_analyzeIter;
        currentIndex++;
        if (area == TheNavAreaListEnd) {
            drawProgressMeter("Analyzing...", 1.0f);
            self->m_processMode = PROCESS_SAVE;
            return;
        }
        CNavArea_ComputeSpotEncounters(area);
        if (!(cv_bot_quicksave.value > 0))
            for (HidingSpot **spot = area->m_hidingSpotBegin; spot != area->m_hidingSpotEnd; spot++) HidingSpot_ClassifySniperSpot(*spot);
        self->m_analyzeIter++;
    }
    drawProgressMeter("Analyzing...", ((xreal)currentIndex / navAreaCount + 1.0f) * 0.5f);
}

/* 187F80: CCSBot_UpdateSaveProcess - done: restart the map with it (the Xbox version does not write the file) */
void CCSBot_UpdateSaveProcess(CCSBot *self)
{
    char filename[256], message[256], command[128];
    sprintf(s_navFilename, "D:\\cstrike\\maps\\%s.nav", STRING(gpGlobals->mapname));
    sprintf(filename, "cstrike\\%s", s_navFilename);
    sprintf(message, "Navigation file '%s' saved.", filename);
    self->m_processMode = PROCESS_NORMAL;
    sprintf(command, "map %s\n", STRING(gpGlobals->mapname));
    g_engfuncs.pfnServerCommand(command);
}
