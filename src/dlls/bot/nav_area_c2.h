#ifndef NAV_AREA_C2_H
#define NAV_AREA_C2_H
/* nav_area_c2.h: the navigation mesh (ReGameDLL nav.h, nav_area.h).  Unlike the PC version, the Xbox build keeps all areas in one
 * array and all connections between them in another (TheNavConnections); an area names a range of it for each direction. */
#include "bot_c2.h"
#define StepHeight 18.0f
#define JumpHeight 41.8f
#define HalfHumanHeight 36.0f
#define GenerationStepSize 25.0f
enum { NAV_CROUCH = 1, NAV_JUMP = 2, NAV_PRECISE = 4, NAV_NO_JUMP = 8 };
enum { GO_NORTH, GO_EAST, GO_SOUTH, GO_WEST, GO_LADDER_UP, GO_LADDER_DOWN, GO_JUMP, NUM_TRAVERSE_TYPES };
enum { NORTH_WEST, NORTH_EAST, SOUTH_EAST, SOUTH_WEST, NUM_CORNERS };
enum { LADDER_UP, LADDER_DOWN };
enum { FASTEST_ROUTE, SAFEST_ROUTE };
enum { IN_COVER = 1, GOOD_SNIPER_SPOT = 2, IDEAL_SNIPER_SPOT = 4 };     /* HidingSpot::m_flags */
#define EYE_HEIGHT 36.0f

/* areas sorted into square cells; a cell is a range of m_cellAreas */
typedef struct {
    float m_cellSize;
    CNavArea **m_cellAreas;
    int *m_cellFirst, *m_cellCount;
    int m_gridSizeX, m_gridSizeY;
    float m_minX, m_minY;
    int m_areaCount;
    CNavArea *m_hashTable[256];
} CNavAreaGrid;
typedef struct { CCSBot *me; int route; } PathCost;                     /* cost function of the bots' path finding */

GLOBAL(CNavAreaGrid, TheNavAreaGrid);             /* 3A0698 */
GLOBAL(CNavArea **, TheNavConnections);           /* 56238C */
GLOBAL(CNavArea *, TheNavAreaListBegin);          /* 56237C */
GLOBAL(CNavArea *, TheNavAreaListEnd);            /* 562380 */
GLOBAL(unsigned, m_masterMarker);                 /* 38070C: CNavArea::m_masterMarker */
GLOBAL(CNavArea *, m_openList);                   /* 552B50: CNavArea::m_openList */
_Static_assert(sizeof(CNavArea) == 0x238 && sizeof(SpotEncounter) == 0x34, "array elements");

void ClientSide_TraceLine(const float *start, const float *end, TraceResult *tr);
void CrossProduct(const float *a, const float *b, float *out);
void AddDirectionVector(float *v, int dir, float amount);
void DirectionToVector2D(int dir, float *v);
bool CNavArea_IsConnected(CNavArea *self, const CNavArea *area, int dir);
bool CNavArea_IsOverlapping(CNavArea *self, const float *pos);
bool CNavArea_Contains(CNavArea *self, const float *pos);
xreal CNavArea_GetZ(CNavArea *self, const float *pos);
void CNavArea_GetClosestPointOnArea(CNavArea *self, const float *pos, float *close);
void CNavArea_ComputePortal(CNavArea *self, CNavArea *to, int dir, float *center, float *halfWidth);
void CNavArea_ComputeClosestPointInPortal(CNavArea *self, CNavArea *to, int dir, const float *fromPos, float *closePos);
bool CNavArea_IsEdge(CNavArea *self, int dir);
void CNavArea_AddToOpenList(CNavArea *self);
void CNavArea_UpdateOnOpenList(CNavArea *self);
CNavArea *CNavArea_RemoveFromOpenList(CNavArea *self);
const float *CNavArea_GetCorner(CNavArea *self, int corner);
bool CNavArea_IsHidingSpotCollision(CNavArea *self, const float *pos);
SpotEncounter *CNavArea_GetSpotEncounter(CNavArea *self, const CNavArea *from, const CNavArea *to);
void CNavArea_DecayDanger(CNavArea *self);
void CNavArea_DrawHidingSpots(CNavArea *self);
bool IsHidingSpotInCover(const float *spot);
void IncreaseDangerNearby(int teamID, float amount, CNavArea *startArea, const float *pos, float maxRadius);
void DrawDanger(void);
bool GetSimpleGroundHeight(const float *pos, float *height, float *normal);
bool GetGroundHeight(const float *pos, float *height, float *normal);
float *FindNearbyHidingSpot(CCSBot *me, const float *pos, CNavArea *startArea, float maxRange, bool isSniper, bool useNearest);
bool IsAreaVisibleFrom(const float *pos, CNavArea *area);

float PathCost_Call(PathCost *self, CNavArea *area, CNavArea *fromArea, const CNavLadder *ladder);
float ApproachAreaCost(CNavArea *area, CNavArea *fromArea, const CNavLadder *ladder);
float NavAreaTravelDistance(CNavArea *startArea, CNavArea *endArea, PathCost *costFunc);
bool NavAreaBuildPath(CNavArea *startArea, CNavArea *goalArea, const float *goalPos, PathCost *costFunc, CNavArea **closestArea);

void CNavAreaGrid_Reset(CNavAreaGrid *self);
void CNavAreaGrid_Initialize(CNavAreaGrid *self, float minX, float maxX, float minY, float maxY);
int CNavAreaGrid_CountNavArea(CNavAreaGrid *self, CNavArea *area);
void CNavAreaGrid_AllocateCells(CNavAreaGrid *self, int entryCount);
void CNavAreaGrid_AddNavArea(CNavAreaGrid *self, CNavArea *area);
CNavArea *CNavAreaGrid_GetNavArea(CNavAreaGrid *self, const float *pos, float beneathLimit);
CNavArea *CNavAreaGrid_GetNearestNavArea(CNavAreaGrid *self, const float *pos, bool anyZ);

/* UTIL_TraceLine for code that also runs on the client side */
static inline void NavTraceLine(const float *start, const float *end, edict_t *skip, TraceResult *tr)
{
    if (g_fClientSide) ClientSide_TraceLine(start, end, tr);
    else UTIL_TraceLine(start, end, ignore_monsters, skip, tr);
}

/* --- searching the graph (inline members of CNavArea) */
static inline void MakeNewMarker(void) { if (++m_masterMarker == 0) m_masterMarker = 1; }
static inline void MarkArea(CNavArea *area) { area->m_marker = m_masterMarker; }
static inline bool IsAreaMarked(const CNavArea *area) { return area->m_marker == m_masterMarker; }
static inline bool IsAreaOpen(const CNavArea *area) { return area->m_openMarker == m_masterMarker; }
static inline void SetParent(CNavArea *area, CNavArea *parent, int how) { area->m_parent = parent; area->m_parentHow = how; }
static inline CNavArea *PopOpenList(void) { return m_openList ? CNavArea_RemoveFromOpenList(m_openList) : NULL; }
static inline float GetDanger(CNavArea *area, int teamID)
{
    CNavArea_DecayDanger(area);
    return area->m_danger[teamID];
}
static inline CNavArea *GetAdjacentArea(CNavArea *area, int dir, int i) { return i < area->m_connectCount[dir] ? TheNavConnections[area->m_connectFirst[dir] + i] : NULL; }

/* walks over all areas that can be reached from an area: through its sides, then by its ladders */
typedef struct { CNavArea *area; int dir, i, ladderDir, ladderTop; void **ladder; } NeighborIterator;
static inline void NeighborIterator_Init(NeighborIterator *it, CNavArea *area)
{
    it->area = area;
    it->dir = 0;
    it->i = 0;
    it->ladderDir = LADDER_UP;
    it->ladderTop = 0;
    it->ladder = area->m_ladder[LADDER_UP].begin;
}
static inline CNavArea *NeighborIterator_Next(NeighborIterator *it, int *how, CNavLadder **ladder)
{
    CNavArea *area = it->area;
    for (; it->dir < NUM_DIRECTIONS; it->dir++, it->i = 0)
        if (it->i < area->m_connectCount[it->dir]) {
            *how = it->dir;
            *ladder = NULL;
            return TheNavConnections[area->m_connectFirst[it->dir] + it->i++];
        }
    for (;;) {
        CNavArea *next;
        if (it->ladder == area->m_ladder[it->ladderDir].end) {
            if (it->ladderDir == LADDER_DOWN) return NULL;
            it->ladderDir = LADDER_DOWN;
            it->ladder = area->m_ladder[LADDER_DOWN].begin;
            continue;
        }
        *ladder = *it->ladder;
        if (it->ladderDir == LADDER_UP) {
            /* the area behind the top is not used: it is hard to get to.  (ladderTop is not reset: only the first ladder counts) */
            if ((*ladder)->m_isDangling || it->ladderTop > 2) {
                it->ladder++;
                continue;
            }
            next = it->ladderTop == 0 ? (*ladder)->m_topForwardArea : it->ladderTop == 1 ? (*ladder)->m_topLeftArea : (*ladder)->m_topRightArea;
            it->ladderTop++;
            *how = GO_LADDER_UP;
        } else {
            next = (*ladder)->m_bottomArea;
            it->ladder++;
            *how = GO_LADDER_DOWN;
        }
        if (next) return next;
    }
}
/* a std::vector of pointers; PtrVector_InsertN is its instance for all pointer types */
typedef struct { int m_alloc; void **begin, **end, **cap; } PtrVector;
void PtrVector_InsertN(void *self, void *pos, int count, const void *value);
void *malloc(unsigned); void free(void *);
static inline void PtrVector_PushBack(PtrVector *v, void *value)
{
    if (v->begin && v->end - v->begin < v->cap - v->begin) *v->end++ = value;
    else PtrVector_InsertN(v, v->end, 1, &value);
}
static inline void PtrVector_Destroy(PtrVector *v)
{
    if (v->begin) free(v->begin);
    v->begin = v->end = v->cap = NULL;
}
typedef struct { int m_alloc; SpotOrder *begin, *end, *cap; } SpotVector;
typedef struct { int m_alloc; SpotEncounter *begin, *end, *cap; } SpotEncounterVector;
void SpotVector_PushBack(SpotVector *self, const SpotOrder *value);
void SpotEncounter_Destroy(SpotEncounter *self);
void SpotEncounterVector_Clear(SpotEncounterVector *self);
void SpotEncounterVector_PushBack(SpotEncounterVector *self, const SpotEncounter *value);
void SpotEncounterVector_Reserve(SpotEncounterVector *self, unsigned count);
#define HidingSpots(area) ((PtrVector *)&(area)->m_hidingSpotAlloc)
#define SpotEncounters(area) ((SpotEncounterVector *)&(area)->m_spotEncounterAlloc)
#define SpotOrders(e) ((SpotVector *)&(e)->m_spotListAlloc)
GLOBAL(int, BlockedID[256]);                      /* 542CD8: areas ApproachAreaCost may not enter */
GLOBAL(int, BlockedIDCount);                      /* 552B6C */
GLOBAL(PtrVector, TheHidingSpotList);             /* 5623A8 */
GLOBAL(PtrVector, goodSizedAreaList);             /* 56235C */

/* --- nav_file.cpp */
typedef struct { void *file; } SteamFile;
typedef enum { NAV_OK, NAV_CANT_ACCESS_FILE, NAV_INVALID_FILE, NAV_BAD_FILE_VERSION, NAV_CORRUPT_DATA } NavErrorType;
GLOBAL(PtrVector, TheNavConnectionVector);        /* 562388: std::vector<CNavArea *> behind TheNavConnections */
GLOBAL(PtrVector, TheNavLadderList);              /* 562398 */
typedef struct { int m_alloc; CNavArea *begin, *end, *cap; } NavAreaVector;
GLOBAL(NavAreaVector, TheNavAreaList);            /* 562378 */
void SteamFile_Close(SteamFile *self);
char *GetBspFilename(void);
CNavArea *CNavArea_Construct(CNavArea *self);
void CNavArea_Destruct(CNavArea *self);
CNavArea *CNavArea_CopyConstruct(CNavArea *self, const CNavArea *from);
CNavArea *CNavArea_Assign(CNavArea *self, const CNavArea *from);
void CNavArea_Load(CNavArea *self, SteamFile *file, unsigned version);
int CNavArea_PostLoad(CNavArea *self);
void DestroyLadders(void);
void DestroyNavigationMap(void);
int LoadNavigationMap(const char *filename);
CNavArea *FindFirstAreaInDirection(const float *start, int dir, float range, float beneathLimit, CBaseEntity *traceIgnore, float *closePos);
void BuildLadders(void);
PtrVector *PtrVector_CopyConstruct(PtrVector *self, const PtrVector *from);
PtrVector *PtrVector_Assign(PtrVector *self, const PtrVector *from);
void PtrVector_Resize(PtrVector *self, unsigned count, void *value);
PtrVector *LadderList_CopyConstruct(PtrVector *self, const PtrVector *from);
void LadderList_Destroy(PtrVector *self);
SpotVector *SpotVector_CopyConstruct(SpotVector *self, const SpotVector *from);
SpotVector *SpotVector_Assign(SpotVector *self, const SpotVector *from);
void SpotVector_Reserve(SpotVector *self, unsigned count);
SpotEncounterVector *SpotEncounterVector_CopyConstruct(SpotEncounterVector *self, const SpotEncounterVector *from);
SpotEncounterVector *SpotEncounterVector_Assign(SpotEncounterVector *self, const SpotEncounterVector *from);
void NavAreaVector_Resize(NavAreaVector *self, unsigned count);
void NavAreaVector_ResizeWith(NavAreaVector *self, unsigned count, CNavArea value);
void NavAreaVector_Erase(NavAreaVector *self, CNavArea **result, CNavArea *pos);

/* --- building blocks of the vectors (nav_containers_c2.c) */
bool PtrVector_Buy(PtrVector *self, unsigned count);
void **Ptr_FillN(void **dest, unsigned count, void *const *value);
void Ptr_UninitFill(void **dest, unsigned count, void *const *value, int unused);
void **Ptr_UninitCopy(void **first, void **last, void **dest, int unused);
void **Ptr_UninitCopy2(void **first, void **last, void **dest);
void **PtrVector_EraseRange(PtrVector *self, void ***result, void **first, void **last);
bool SpotVector_Buy(SpotVector *self, unsigned count);
void SpotPair_UninitializedFill(void *dest, int count, const void *value, int unused);
SpotOrder *SpotOrder_Copy(const SpotOrder *first, const SpotOrder *last, SpotOrder *dest);
SpotOrder *SpotOrder_UninitCopy(const SpotOrder *first, const SpotOrder *last, SpotOrder *dest, int unused);
SpotEncounter *SpotEncounter_CopyConstruct(SpotEncounter *self, const SpotEncounter *from);
int SpotEncounterVector_Size(const SpotEncounterVector *self);
bool SpotEncounterVector_Buy(SpotEncounterVector *self, unsigned count);
void SpotEncounter_DestroyRange(SpotEncounter *first, SpotEncounter *last);
void SpotEncounter_Fill(SpotEncounter *first, SpotEncounter *last, const SpotEncounter *value);
void SpotEncounter_UninitFill(SpotEncounter *dest, unsigned count, int unused, const SpotEncounter *value);
SpotEncounter *SpotEncounter_UninitCopy(const SpotEncounter *first, const SpotEncounter *last, SpotEncounter *dest, int unused);
SpotEncounter *SpotEncounter_UninitCopy2(const SpotEncounter *first, const SpotEncounter *last, SpotEncounter *dest);
SpotEncounter *SpotEncounter_Copy(const SpotEncounter *first, const SpotEncounter *last, SpotEncounter *dest);
SpotEncounter *SpotEncounter_CopyBackward(const SpotEncounter *first, const SpotEncounter *last, SpotEncounter *destEnd);
void SpotEncounterVector_InsertN(SpotEncounterVector *self, SpotEncounter *pos, unsigned count, const SpotEncounter *value);
SpotEncounter **SpotEncounterVector_Insert(SpotEncounterVector *self, SpotEncounter **result, SpotEncounter *pos, const SpotEncounter *value);
int NavAreaVector_Size(const NavAreaVector *self);
void CNavArea_DestroyRange(CNavArea *first, CNavArea *last);
void NavAreaVector_Destroy(NavAreaVector *self);
void CNavArea_Fill(CNavArea *first, CNavArea *last, const CNavArea *value);
CNavArea *CNavArea_CopyBackward(const CNavArea *first, const CNavArea *last, CNavArea *destEnd);
void CNavArea_UninitFill(CNavArea *dest, unsigned count, const CNavArea *value, int unused);
CNavArea *CNavArea_UninitCopy(const CNavArea *first, const CNavArea *last, CNavArea *dest, int unused);
CNavArea **NavAreaVector_EraseRange(NavAreaVector *self, CNavArea **result, CNavArea *first, CNavArea *last);
void NavAreaVector_InsertN(NavAreaVector *self, CNavArea *pos, unsigned count, const CNavArea *value);

/* --- analysis of the map (nav_area.cpp) */
HidingSpot *HidingSpot_Construct(HidingSpot *self);
HidingSpot *HidingSpot_ConstructAt(HidingSpot *self, const float *pos, byte flags);
void CleanupApproachAreaAnalysisPrep(void);
void CNavArea_AddSpotEncounters(CNavArea *self, CNavArea *from, int fromDir, CNavArea *to, int toDir);
void CNavArea_Draw(CNavArea *self, byte red, byte green, byte blue, int duration);
void DestroyHidingSpots(void);
void ApproachAreaAnalysisPrep(void);
void CNavArea_ComputeHidingSpots(CNavArea *self);
void CNavArea_ComputeSpotEncounters(CNavArea *self);
void CNavArea_ComputeApproachAreas(CNavArea *self);
void HidingSpot_ClassifySniperSpot(HidingSpot *spot);
#endif
