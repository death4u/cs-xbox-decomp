/* nav_file_c2.c - loading navigation files; ladders; the containers of the mesh (decompiled from default.xbe; ReGameDLL nav_file.cpp, nav_area.cpp) */
#include "nav_area_c2.h"
GLOBAL(IFileSystem *, g_pFileSystem);             /* 438C28 */
GLOBAL(int, m_nextHidingSpotID);                  /* 380710 */
GLOBAL(int, m_nextAreaID);                        /* 380708: CNavArea::m_nextID */
GLOBAL(bool, m_isReset);                          /* 552B54: CNavArea::m_isReset, areas are being destroyed on purpose */
GLOBAL(char, s_bspFilename[256]);                 /* 5BE0A0 */
void Sys_Error(const char *format, ...);
enum { at_console = 1 };
enum { NAV_MAGIC_NUMBER = 0xFEEDFACE, NAV_VERSION = 5 };

/* 17AEC0: SteamFile_Close */
void SteamFile_Close(SteamFile *self)
{
    if (!self->file) return;
    V_IFileSystem_Close(g_pFileSystem, self->file);
    self->file = NULL;
}
/* p3 (docs/bot_cost.md, the nav-map load): LoadNavigationMap reads the file through a 64 KB buffer instead of one
 * file-system call per field (243 182 calls for de_aztec).  The same bytes and the same counts reach the parser (the
 * file system returns full reads until the end of the file); only the number of IFileSystem::Read calls changes, so
 * it is on in the Vita build and off in the test build, where the call log is compared with the original's
 * (tests/test_nav_real_p3.py runs it both ways on de_aztec's file and compares the meshes). */
#ifdef PLATFORM_VITA
int g_navBufferedRead = 1;
#else
int g_navBufferedRead = 0;
#endif
static struct { void *file; int pos, len, on; unsigned char data[0x10000]; } s_navBuf;
static int Read(void *output, int size, SteamFile *file)
{
    if (!s_navBuf.on || file->file != s_navBuf.file) return V_IFileSystem_Read(g_pFileSystem, output, size, file->file);
    int done = 0;
    while (done < size) {
        if (s_navBuf.pos == s_navBuf.len) {
            s_navBuf.pos = 0;
            s_navBuf.len = V_IFileSystem_Read(g_pFileSystem, s_navBuf.data, sizeof s_navBuf.data, file->file);
            if (s_navBuf.len <= 0) { s_navBuf.len = 0; break; }
        }
        int k = s_navBuf.len - s_navBuf.pos;
        if (k > size - done) k = size - done;
        memcpy((char *)output + done, s_navBuf.data + s_navBuf.pos, k);
        s_navBuf.pos += k; done += k;
    }
    return done;
}

/* 17AEE0: GetBspFilename */
char *GetBspFilename(void)
{
    sprintf(s_bspFilename, "maps\\%s.bsp", STRING(gpGlobals->mapname));
    int length = 0;
    while (s_bspFilename[length]) length++;
    if (length < 3) return NULL;
    s_bspFilename[length - 3] = 'b';
    s_bspFilename[length - 2] = 's';
    s_bspFilename[length - 1] = 'p';
    return s_bspFilename;
}

/* --- std::vector<T *>: also CNavArea *, HidingSpot *, CNavLadder * */
static inline unsigned PtrVector_Size(const PtrVector *v) { return v->begin ? v->end - v->begin : 0; }

/* 1820C0: PtrVector_CopyConstruct */
PtrVector *PtrVector_CopyConstruct(PtrVector *self, const PtrVector *from)
{
    unsigned count = PtrVector_Size(from);
    self->begin = self->end = self->cap = NULL;
    if (count) {
        self->begin = malloc(count * sizeof(void *));
        self->end = self->cap = self->begin + count;
        for (unsigned i = 0; i < count; i++) self->begin[i] = from->begin[i];
    }
    return self;
}
/* 182000: LadderList_CopyConstruct - the same as a member function */
PtrVector *LadderList_CopyConstruct(PtrVector *self, const PtrVector *from) { return PtrVector_CopyConstruct(self, from); }
/* 180E10: LadderList_Destroy */
void LadderList_Destroy(PtrVector *self) { PtrVector_Destroy(self); }

/* 1827D0: PtrVector_Assign */
PtrVector *PtrVector_Assign(PtrVector *self, const PtrVector *from)
{
    if (self == from) return self;
    unsigned count = PtrVector_Size(from);
    if (!count) {
        PtrVector_Destroy(self);
        return self;
    }
    if (count > (unsigned)(self->begin ? self->cap - self->begin : 0)) {
        if (self->begin) free(self->begin);
        self->begin = malloc(count * sizeof(void *));
        self->cap = self->begin + count;
    }
    memmove(self->begin, from->begin, count * sizeof(void *));
    self->end = self->begin + count;
    return self;
}

/* 1812F0: PtrVector_Resize */
void PtrVector_Resize(PtrVector *self, unsigned count, void *value)
{
    unsigned size = PtrVector_Size(self), cap = self->begin ? self->cap - self->begin : 0;
    if (size >= count) {
        if (self->begin && count < size) self->end = self->begin + count;
        return;
    }
    if (cap < count) {
        cap += cap / 2;
        if (cap < count) cap = count;
        void **block = malloc(cap * sizeof(void *));
        for (unsigned i = 0; i < size; i++) block[i] = self->begin[i];
        if (self->begin) free(self->begin);
        self->begin = block;
        self->cap = block + cap;
    }
    for (unsigned i = size; i < count; i++) self->begin[i] = value;
    self->end = self->begin + count;
}

/* --- std::vector<SpotOrder> */
static inline unsigned SpotVector_Size(const SpotVector *v) { return v->begin ? v->end - v->begin : 0; }

/* 182170: SpotVector_CopyConstruct */
SpotVector *SpotVector_CopyConstruct(SpotVector *self, const SpotVector *from)
{
    unsigned count = SpotVector_Size(from);
    self->begin = self->end = self->cap = NULL;
    if (count) {
        self->begin = malloc(count * sizeof(SpotOrder));
        self->end = self->cap = self->begin + count;
        for (unsigned i = 0; i < count; i++) self->begin[i] = from->begin[i];
    }
    return self;
}

/* 182910: SpotVector_Assign */
SpotVector *SpotVector_Assign(SpotVector *self, const SpotVector *from)
{
    if (self == from) return self;
    unsigned count = SpotVector_Size(from);
    if (!count) {
        if (self->begin) free(self->begin);
        self->begin = self->end = self->cap = NULL;
        return self;
    }
    if (count > (unsigned)(self->begin ? self->cap - self->begin : 0)) {
        if (self->begin) free(self->begin);
        self->begin = malloc(count * sizeof(SpotOrder));
        self->cap = self->begin + count;
    }
    for (unsigned i = 0; i < count; i++) self->begin[i] = from->begin[i];
    self->end = self->begin + count;
    return self;
}

/* 180E40: SpotVector_Reserve */
void SpotVector_Reserve(SpotVector *self, unsigned count)
{
    unsigned size = SpotVector_Size(self);
    if ((unsigned)(self->begin ? self->cap - self->begin : 0) >= count) return;
    SpotOrder *block = malloc(count * sizeof(SpotOrder));
    for (unsigned i = 0; i < size; i++) block[i] = self->begin[i];
    if (self->begin) free(self->begin);
    self->begin = block;
    self->end = block + size;
    self->cap = block + count;
}

/* --- std::vector<SpotEncounter> (the rest is in nav_analysis_c2.c) */
#define ConstructEncounters(to, from, end) SpotEncounter_UninitCopy(from, end, to, 0)

/* 182220: SpotEncounterVector_CopyConstruct */
SpotEncounterVector *SpotEncounterVector_CopyConstruct(SpotEncounterVector *self, const SpotEncounterVector *from)
{
    unsigned count = SpotEncounterVector_Size(from);
    self->begin = self->end = self->cap = NULL;
    if (count) {
        self->begin = malloc(count * sizeof(SpotEncounter));
        self->end = self->cap = self->begin + count;
        ConstructEncounters(self->begin, from->begin, from->end);
    }
    return self;
}

/* 182A60: SpotEncounterVector_Assign */
SpotEncounterVector *SpotEncounterVector_Assign(SpotEncounterVector *self, const SpotEncounterVector *from)
{
    if (self == from) return self;
    unsigned count = SpotEncounterVector_Size(from), size = SpotEncounterVector_Size(self);
    if (!count) {
        SpotEncounterVector_Clear(self);
        return self;
    }
    if (count > (unsigned)(self->begin ? self->cap - self->begin : 0)) {
        SpotEncounterVector_Clear(self);
        self->begin = malloc(count * sizeof(SpotEncounter));
        self->cap = self->begin + count;
        size = 0;
    }
    SpotEncounter_Copy(from->begin, from->begin + (count < size ? count : size), self->begin);
    if (count > size) ConstructEncounters(self->begin + size, from->begin + size, from->end);
    for (unsigned i = count; i < size; i++) SpotEncounter_Destroy(&self->begin[i]);
    self->end = self->begin + count;
    return self;
}

/* --- CNavArea */
#define Overlaps(area) ((PtrVector *)&(area)->m_overlapAlloc)
#define Ladders(area, dir) ((PtrVector *)&(area)->m_ladder[dir])

/* 17B1B0: CNavArea_Construct */
CNavArea *CNavArea_Construct(CNavArea *self)
{
    self->m_hidingSpotBegin = self->m_hidingSpotEnd = self->m_hidingSpotCap = NULL;
    self->m_spotEncounterBegin = self->m_spotEncounterEnd = self->m_spotEncounterCap = NULL;
    for (int i = 0; i < 2; i++) self->m_ladder[i].begin = self->m_ladder[i].end = self->m_ladder[i].cap = NULL;
    self->m_overlapBegin = self->m_overlapEnd = self->m_overlapCap = NULL;
    self->m_marker = 0;
    self->m_parent = NULL;
    self->m_parentHow = GO_NORTH;
    self->m_attributeFlags = 0;
    for (int i = 0; i < 2; i++) self->m_clearedTimestamp[i] = self->m_danger[i] = self->m_dangerTimestamp[i] = 0;
    self->m_approachCount = 0;
    self->m_prevHash = self->m_nextHash = NULL;
    self->m_id = m_nextAreaID++;
    return self;
}

/* 17B270: CNavArea_Destruct */
void CNavArea_Destruct(CNavArea *self)
{
    if (!m_isReset) Sys_Error("Destroying a nav area!!\n", 1);
    PtrVector_Destroy(Overlaps(self));
    LadderList_Destroy(Ladders(self, LADDER_DOWN));
    LadderList_Destroy(Ladders(self, LADDER_UP));
    SpotEncounterVector_Clear(SpotEncounters(self));
    PtrVector_Destroy(HidingSpots(self));
}

/* everything but the lists */
static inline void CopyAreaData(CNavArea *self, const CNavArea *from)
{
    self->m_id = from->m_id;
    VectorCopy(from->m_lo, self->m_lo);
    VectorCopy(from->m_hi, self->m_hi);
    VectorCopy(from->m_center, self->m_center);
    self->m_attributeFlags = from->m_attributeFlags;
    self->m_neZ = from->m_neZ;
    self->m_swZ = from->m_swZ;
    for (int i = 0; i < 2; i++) {
        self->m_clearedTimestamp[i] = from->m_clearedTimestamp[i];
        self->m_danger[i] = from->m_danger[i];
        self->m_dangerTimestamp[i] = from->m_dangerTimestamp[i];
    }
    for (int i = 0; i < 16; i++) self->m_approach[i] = from->m_approach[i];
    self->m_approachCount = from->m_approachCount;
    self->m_marker = from->m_marker;
    self->m_parent = from->m_parent;
    self->m_parentHow = from->m_parentHow;
    self->m_totalCost = from->m_totalCost;
    self->m_costSoFar = from->m_costSoFar;
    self->m_nextOpen = from->m_nextOpen;
    self->m_prevOpen = from->m_prevOpen;
    self->m_openMarker = from->m_openMarker;
    for (int i = 0; i < NUM_DIRECTIONS; i++) {
        self->m_connectFirst[i] = from->m_connectFirst[i];
        self->m_connectCount[i] = from->m_connectCount[i];
        self->m_x210[i] = from->m_x210[i];
    }
    self->m_prevHash = from->m_prevHash;
    self->m_nextHash = from->m_nextHash;
}

/* 181E00: CNavArea_CopyConstruct */
CNavArea *CNavArea_CopyConstruct(CNavArea *self, const CNavArea *from)
{
    CopyAreaData(self, from);
    PtrVector_CopyConstruct(HidingSpots(self), HidingSpots(from));
    SpotEncounterVector_CopyConstruct(SpotEncounters(self), SpotEncounters(from));
    for (int i = 0; i < 2; i++) LadderList_CopyConstruct(Ladders(self, i), Ladders(from, i));
    PtrVector_CopyConstruct(Overlaps(self), Overlaps(from));
    return self;
}

/* 1825A0: CNavArea_Assign */
CNavArea *CNavArea_Assign(CNavArea *self, const CNavArea *from)
{
    CopyAreaData(self, from);
    PtrVector_Assign(HidingSpots(self), HidingSpots(from));
    SpotEncounterVector_Assign(SpotEncounters(self), SpotEncounters(from));
    for (int i = 0; i < 2; i++) PtrVector_Assign(Ladders(self, i), Ladders(from, i));
    PtrVector_Assign(Overlaps(self), Overlaps(from));
    return self;
}

/* 181360: NavAreaVector_ResizeWith - new areas are copies of the value, which is passed (and destroyed) by value */
void NavAreaVector_ResizeWith(NavAreaVector *self, unsigned count, CNavArea value)
{
    CNavArea *result;
    unsigned size = NavAreaVector_Size(self);
    if (count > size) NavAreaVector_InsertN(self, self->end, count - size, &value);
    else if (self->begin && count < size) NavAreaVector_EraseRange(self, &result, self->begin + count, self->end);
    CNavArea_Destruct(&value);
}

/* 1810E0: NavAreaVector_Resize - new areas are copies of a default one */
void NavAreaVector_Resize(NavAreaVector *self, unsigned count)
{
    CNavArea value;                                         /* what CNavArea_Construct leaves alone stays undefined, as in the original */
    CNavArea_Construct(&value);
    NavAreaVector_ResizeWith(self, count, value);
}

/* 182C00: NavAreaVector_Erase */
void NavAreaVector_Erase(NavAreaVector *self, CNavArea **result, CNavArea *pos)
{
    for (CNavArea *area = pos + 1; area != self->end; area++) CNavArea_Assign(area - 1, area);
    CNavArea_Destruct(self->end - 1);
    self->end--;
    *result = pos;
}

/* 17BF50: DestroyLadders */
void NavConnCacheInvalidate(void);                /* nav_area_c2.c: the A* reverse-connection table (docs/bot_cost.md) */
void NavConnCacheBuild(void);
void DestroyLadders(void)
{
    NavConnCacheInvalidate();
    while (TheNavLadderList.begin && TheNavLadderList.end - TheNavLadderList.begin) {
        void *ladder = *TheNavLadderList.begin;
        memmove(TheNavLadderList.begin, TheNavLadderList.begin + 1, (TheNavLadderList.end - TheNavLadderList.begin - 1) * sizeof(void *));
        TheNavLadderList.end--;
        if (ladder) free(ladder);
    }
}

/* 17BFB0: DestroyNavigationMap */
void DestroyNavigationMap(void)
{
    NavConnCacheInvalidate();
    m_isReset = true;
    while (TheNavAreaList.begin && TheNavAreaList.end - TheNavAreaList.begin) {
        /* (the original treats the areas like single objects of the PC version's list: it destroys the next one,
         * which has just moved to the front, a second time and frees the start of the array for each) */
        CNavArea *area = TheNavAreaList.begin, *next;
        NavAreaVector_Erase(&TheNavAreaList, &next, area);
        if (area) {
            CNavArea_Destruct(area);
            free(area);
        }
    }
    PtrVector_Destroy(&TheNavConnectionVector);
    m_isReset = false;
    DestroyLadders();
    DestroyHidingSpots();
    CNavAreaGrid_Reset(&TheNavAreaGrid);
}

/* 17B420: CNavArea_Load */
void CNavArea_Load(CNavArea *self, SteamFile *file, unsigned version)
{
    byte count, dir;
    /* id, attributes, extent */
    Read(&self->m_id, 4, file);
    if ((unsigned)self->m_id >= (unsigned)m_nextAreaID) m_nextAreaID = self->m_id + 1;
    Read(&self->m_attributeFlags, 1, file);
    Read(self->m_lo, sizeof(vec3_t) * 2, file);
    for (int i = 0; i < 3; i++) self->m_center[i] = ((xreal)self->m_hi[i] + self->m_lo[i]) * 0.5f;
    Read(&self->m_neZ, 4, file);
    Read(&self->m_swZ, 4, file);

    /* connections: ids for now, see CNavArea_PostLoad */
    for (int d = 0; d < NUM_DIRECTIONS; d++) {
        unsigned connectCount;
        Read(&connectCount, 4, file);
        int first = PtrVector_Size(&TheNavConnectionVector);
        self->m_connectFirst[d] = first;
        self->m_connectCount[d] = connectCount;
        PtrVector_Resize(&TheNavConnectionVector, first + connectCount, NULL);
        for (unsigned i = 0; i < connectCount; i++) Read(&TheNavConnections[self->m_connectFirst[d] + i], 4, file);
    }

    /* hiding spots */
    Read(&count, 1, file);
    for (int i = 0; i < count; i++) {
        HidingSpot *spot;
        if (version == 1) {
            vec3_t pos;
            Read(pos, sizeof(vec3_t), file);
            spot = malloc(sizeof(HidingSpot));
            if (spot) HidingSpot_ConstructAt(spot, pos, IN_COVER);
        } else {
            spot = malloc(sizeof(HidingSpot));
            if (spot) HidingSpot_Construct(spot);
            Read(&spot->m_id, 4, file);
            Read(spot->m_pos, sizeof(vec3_t), file);
            Read(&spot->m_flags, 1, file);
            if ((unsigned)spot->m_id >= (unsigned)m_nextHidingSpotID) m_nextHidingSpotID = spot->m_id + 1;
        }
        PtrVector_PushBack(HidingSpots(self), spot);
    }

    /* approach areas */
    Read(&self->m_approachCount, 1, file);
    for (int a = 0; a < self->m_approachCount; a++) {
        byte how;
        ApproachInfo *info = &self->m_approach[a];
        Read(&info->here, 4, file);
        Read(&info->prev, 4, file);
        Read(&how, 1, file);
        info->prevToHereHow = how;
        Read(&info->next, 4, file);
        Read(&how, 1, file);
        info->hereToNextHow = how;
    }

    /* spot encounters */
    unsigned encounterCount;
    Read(&encounterCount, 4, file);
    if (version < 3) {
        /* old format: read and forget */
        for (unsigned e = 0; e < encounterCount; e++) {
            CNavArea *from, *to;
            vec3_t pathFrom, pathTo, pos;
            float t;
            Read(&from, 4, file);
            Read(&to, 4, file);
            Read(pathFrom, sizeof(vec3_t), file);
            Read(pathTo, sizeof(vec3_t), file);
            Read(&count, 1, file);
            for (int s = 0; s < count; s++) {
                Read(pos, sizeof(vec3_t), file);
                Read(&t, 4, file);
            }
        }
    } else {
        SpotEncounterVector_Reserve(SpotEncounters(self), encounterCount);
        for (unsigned e = 0; e < encounterCount; e++) {
            SpotEncounter encounter;
            encounter.m_spotListBegin = encounter.m_spotListEnd = encounter.m_spotListCap = NULL;
            Read(&encounter.m_from, 4, file);
            Read(&dir, 1, file);
            encounter.m_fromDir = dir;
            Read(&encounter.m_to, 4, file);
            Read(&dir, 1, file);
            encounter.m_toDir = dir;
            Read(&count, 1, file);
            SpotVector_Reserve(SpotOrders(&encounter), count);
            for (int s = 0; s < count; s++) {
                SpotOrder order;
                byte t;
                Read(&order.spot, 4, file);
                Read(&t, 1, file);
                order.t = t * (float)(1.0f / 255.0f);
                SpotVector_PushBack(SpotOrders(&encounter), &order);
            }
            SpotEncounterVector_PushBack(SpotEncounters(self), &encounter);
            if (encounter.m_spotListBegin) free(encounter.m_spotListBegin);
        }
    }
    if (version >= NAV_VERSION) {
        unsigned short place;                               /* not used on the Xbox */
        Read(&place, 2, file);
    }
}

/* TheNavAreaGrid.GetNavAreaByID */
static inline CNavArea *AreaByID(unsigned id)
{
    if (!id) return NULL;
    for (CNavArea *area = TheNavAreaGrid.m_hashTable[id & 0xFF]; area; area = area->m_nextHash)
        if ((unsigned)area->m_id == id) return area;
    return NULL;
}
/* p3 (docs/bot_cost.md): during LoadNavigationMap's PostLoad pass the hiding spots are found through a hash table
 * built from TheHidingSpotList in list order (the first spot of an id wins, as in the linear search), and the areas
 * above / below an area come from the grid cells its extent covers, tested in list order.  The results are the
 * original's (tests/test_nav_real_p3.py on de_aztec, test_nav_file_c24.py); 7.5 M spot comparisons and 1.2 M area
 * pairs become about 40 000 lookups and 20 000 pairs.  Outside that pass (and for meshes the tables cannot take)
 * the original loops run. */
enum { NAV_FAST_SPOTS = 1 << 13, NAV_FAST_AREAS = 1 << 13 };
static struct { unsigned id; HidingSpot *spot; } s_spotHash[2 * NAV_FAST_SPOTS];
static unsigned s_spotMask;
static int s_fastSpots, s_fastOverlaps;
static unsigned short s_areaStamp[NAV_FAST_AREAS], s_stampNow;
static int s_cand[NAV_FAST_AREAS];
static inline unsigned SpotHash(unsigned id) { return (id * 2654435761u) & s_spotMask; }
static void NavFastPostLoadBegin(void)
{
    unsigned spots = PtrVector_Size(&TheHidingSpotList), areas = TheNavAreaListEnd - TheNavAreaListBegin;
    s_fastSpots = s_fastOverlaps = 0;
    if (spots <= NAV_FAST_SPOTS) {
        int ok = 1;
        for (s_spotMask = 15; s_spotMask + 1 < 2 * spots; s_spotMask = s_spotMask * 2 + 1) ;
        memset(s_spotHash, 0, (s_spotMask + 1) * sizeof s_spotHash[0]);
        for (void **p = TheHidingSpotList.begin; p != TheHidingSpotList.end && ok; p++) {
            HidingSpot *s = *p;
            if (!s) { ok = 0; break; }
            unsigned h = SpotHash((unsigned)s->m_id);
            while (s_spotHash[h].spot && s_spotHash[h].id != (unsigned)s->m_id) h = (h + 1) & s_spotMask;
            if (!s_spotHash[h].spot) { s_spotHash[h].id = (unsigned)s->m_id; s_spotHash[h].spot = s; }   /* the first one wins */
        }
        s_fastSpots = ok;
    }
    if (areas <= NAV_FAST_AREAS && TheNavAreaGrid.m_cellAreas) {
        int ok = 1;
        for (CNavArea *a = TheNavAreaListBegin; a != TheNavAreaListEnd; a++)
            if (!(a->m_lo[0] <= a->m_hi[0]) || !(a->m_lo[1] <= a->m_hi[1])) { ok = 0; break; }   /* inverted / NaN: the grid misses it */
        s_fastOverlaps = ok;
        memset(s_areaStamp, 0, sizeof s_areaStamp); s_stampNow = 0;
    }
}
static void NavFastPostLoadEnd(void) { s_fastSpots = s_fastOverlaps = 0; }
/* the grid's cell of a coordinate: CNavAreaGrid's WorldToGridX / WorldToGridY (nav_area_c2.c), the same expression */
static inline int NavClamp(int i, int count) { return i < 0 ? 0 : i >= count ? count - 1 : i; }
static inline int NavGridX(float wx) { return NavClamp((int)(((xreal)wx - TheNavAreaGrid.m_minX) * (1.0f / (xreal)TheNavAreaGrid.m_cellSize)), TheNavAreaGrid.m_gridSizeX); }
static inline int NavGridY(float wy) { return NavClamp((int)(((xreal)wy - TheNavAreaGrid.m_minY) * (1.0f / (xreal)TheNavAreaGrid.m_cellSize)), TheNavAreaGrid.m_gridSizeY); }
/* the areas whose extent overlaps self's (strictly, in x and y), pushed in list order.  Two such areas share a point
 * strictly inside both, and that point's cell is in both areas' cell ranges (the cell of a coordinate never decreases
 * with it), so every one of them is in a cell of self's range. */
static void NavOverlapsFast(CNavArea *self)
{
    int n = 0, loX = NavGridX(self->m_lo[0]), hiX = NavGridX(self->m_hi[0]), loY = NavGridY(self->m_lo[1]), hiY = NavGridY(self->m_hi[1]);
    if (++s_stampNow == 0) { memset(s_areaStamp, 0, sizeof s_areaStamp); s_stampNow = 1; }
    for (int y = loY; y <= hiY; y++)
        for (int x = loX; x <= hiX; x++) {
            int cell = x + y * TheNavAreaGrid.m_gridSizeX;
            CNavArea **c = &TheNavAreaGrid.m_cellAreas[TheNavAreaGrid.m_cellFirst[cell]];
            for (int i = 0, k = TheNavAreaGrid.m_cellCount[cell]; i < k; i++) {
                int idx = c[i] - TheNavAreaListBegin;
                if (s_areaStamp[idx] != s_stampNow) {
                    s_areaStamp[idx] = s_stampNow;
                    int j = n++;                                   /* insertion: s_cand stays in list order */
                    while (j > 0 && s_cand[j - 1] > idx) { s_cand[j] = s_cand[j - 1]; j--; }
                    s_cand[j] = idx;
                }
            }
        }
    for (int i = 0; i < n; i++) {
        CNavArea *area = &TheNavAreaListBegin[s_cand[i]];
        if (area != self && area->m_lo[0] < self->m_hi[0] && area->m_hi[0] > self->m_lo[0] && area->m_lo[1] < self->m_hi[1] && area->m_hi[1] > self->m_lo[1]) PtrVector_PushBack(Overlaps(self), area);
    }
}
static inline HidingSpot *SpotByID(unsigned id)
{
    if (s_fastSpots) {
        for (unsigned h = SpotHash(id); s_spotHash[h].spot; h = (h + 1) & s_spotMask)
            if (s_spotHash[h].id == id) return s_spotHash[h].spot;
        return NULL;
    }
    for (void **p = TheHidingSpotList.begin; p != TheHidingSpotList.end; p++)
        if ((unsigned)((HidingSpot *)*p)->m_id == id) return *p;
    return NULL;
}
#define RESOLVE(area) ((area) = AreaByID((unsigned)(area)))

/* 17BBC0: CNavArea_PostLoad - turn the ids into pointers, when all areas are loaded */
int CNavArea_PostLoad(CNavArea *self)
{
    int error = NAV_OK;
    float halfWidth;
    for (int d = 0; d < NUM_DIRECTIONS; d++) {
        unsigned first = self->m_connectFirst[d], end = first + self->m_connectCount[d];
        for (unsigned i = first; i < end; i++) {
            bool isConnected = TheNavConnections[i] != NULL;
            if (!RESOLVE(TheNavConnections[i]) && isConnected) {
                CONSOLE_ECHO("ERROR: Corrupt navigation data. Cannot connect Navigation Areas.\n");
                error = NAV_CORRUPT_DATA;
            }
        }
    }
    for (int a = 0; a < self->m_approachCount; a++) {
        RESOLVE(self->m_approach[a].here);
        RESOLVE(self->m_approach[a].prev);
        RESOLVE(self->m_approach[a].next);
    }
    for (SpotEncounter *e = self->m_spotEncounterBegin; e != self->m_spotEncounterEnd; e++) {
        if (!RESOLVE(e->m_from)) {
            CONSOLE_ECHO("ERROR: Corrupt navigation data. Missing \"from\" Navigation Area for Encounter Spot.\n");
            error = NAV_CORRUPT_DATA;
        }
        if (!RESOLVE(e->m_to)) {
            CONSOLE_ECHO("ERROR: Corrupt navigation data. Missing \"to\" Navigation Area for Encounter Spot.\n");
            error = NAV_CORRUPT_DATA;
        }
        if (e->m_from && e->m_to) {
            /* the path through this area */
            CNavArea_ComputePortal(self, e->m_to, e->m_toDir, e->m_pathTo, &halfWidth);
            CNavArea_ComputePortal(self, e->m_from, e->m_fromDir, e->m_pathFrom, &halfWidth);
            e->m_pathFrom[2] = CNavArea_GetZ(e->m_from, e->m_pathFrom) + EYE_HEIGHT;
            e->m_pathTo[2] = CNavArea_GetZ(e->m_to, e->m_pathTo) + EYE_HEIGHT;
        }
        for (SpotOrder *order = e->m_spotListBegin; order != e->m_spotListEnd; order++)
            if (!(order->spot = SpotByID((unsigned)order->spot))) {
                CONSOLE_ECHO("ERROR: Corrupt navigation data. Missing Hiding Spot\n");
                error = NAV_CORRUPT_DATA;
            }
    }
    /* areas above or below this one */
    if (s_fastOverlaps && self->m_lo[0] <= self->m_hi[0] && self->m_lo[1] <= self->m_hi[1]) { NavOverlapsFast(self); return error; }
    for (CNavArea *area = TheNavAreaListBegin; area != TheNavAreaListEnd; area++)
        if (area != self && area->m_lo[0] < self->m_hi[0] && area->m_hi[0] > self->m_lo[0] && area->m_lo[1] < self->m_hi[1] && area->m_hi[1] > self->m_lo[1]) PtrVector_PushBack(Overlaps(self), area);
    return error;
}

/* 17C060: LoadNavigationMap */
int LoadNavigationMap(const char *filename)
{
    SteamFile file;
    unsigned magic, version, count;
    float loX = 9999999999.9f, loY = 9999999999.9f, hiX = -9999999999.9f, hiY = -9999999999.9f;
    DestroyNavigationMap();
    m_nextAreaID = 1;
    file.file = V_IFileSystem_Open(g_pFileSystem, filename, "rb", NULL);
    if (!file.file) return NAV_CANT_ACCESS_FILE;
    s_navBuf.on = g_navBufferedRead; s_navBuf.file = file.file; s_navBuf.pos = s_navBuf.len = 0;

    if (Read(&magic, 4, &file) != 4 || magic != NAV_MAGIC_NUMBER) {
        CONSOLE_ECHO("ERROR: Invalid navigation file '%s'.\n", filename);
        s_navBuf.on = 0; V_IFileSystem_Close(g_pFileSystem, file.file);
        return NAV_INVALID_FILE;
    }
    if (Read(&version, 4, &file) != 4 || version > NAV_VERSION) {
        CONSOLE_ECHO("ERROR: Unknown navigation file version.\n");
        s_navBuf.on = 0; V_IFileSystem_Close(g_pFileSystem, file.file);
        return NAV_BAD_FILE_VERSION;
    }
    if (version >= 4) {
        unsigned bspSize;                                   /* the PC version compares it with the size of the map */
        Read(&bspSize, 4, &file);
        if (!GetBspFilename()) {
            s_navBuf.on = 0; SteamFile_Close(&file);
            return NAV_INVALID_FILE;
        }
    }
    if (version >= 5) {
        /* the names of the places: not used on the Xbox */
        unsigned short placeCount, length;
        char placeName[256];
        Read(&placeCount, 2, &file);
        for (int i = 0; i < placeCount; i++) {
            Read(&length, 2, &file);
            Read(placeName, length, &file);
        }
    }

    Read(&count, 4, &file);
    m_isReset = true;
    NavAreaVector_Resize(&TheNavAreaList, count);
    m_isReset = false;
    for (unsigned i = 0; i < count; i++) {
        CNavArea *area = &TheNavAreaListBegin[i];
        CNavArea_Load(area, &file, version);
        if (area->m_lo[0] >= area->m_hi[0] || area->m_lo[1] >= area->m_hi[1]) CONSOLE_ECHO("WARNING: Navigation Area #%d is degenerate\n", area->m_id);
        if (area->m_lo[0] < loX) loX = area->m_lo[0];
        if (area->m_lo[1] < loY) loY = area->m_lo[1];
        if (area->m_hi[0] > hiX) hiX = area->m_hi[0];
        if (area->m_hi[1] > hiY) hiY = area->m_hi[1];
    }
    s_navBuf.on = 0; V_IFileSystem_Close(g_pFileSystem, file.file);

    /* sort them into the grid */
    CNavAreaGrid_Initialize(&TheNavAreaGrid, loX, hiX, loY, hiY);
    int entryCount = 0;
    for (CNavArea *area = TheNavAreaListBegin; area != TheNavAreaListEnd; area++) entryCount += CNavAreaGrid_CountNavArea(&TheNavAreaGrid, area);
    CNavAreaGrid_AllocateCells(&TheNavAreaGrid, entryCount);
    for (CNavArea *area = TheNavAreaListBegin; area != TheNavAreaListEnd; area++) CNavAreaGrid_AddNavArea(&TheNavAreaGrid, area);
    NavFastPostLoadBegin();
    for (CNavArea *area = TheNavAreaListBegin; area != TheNavAreaListEnd; area++) CNavArea_PostLoad(area);
    NavFastPostLoadEnd();
    return NAV_OK;
}

/* 17C420: FindFirstAreaInDirection - step away from the point until there is an area or a wall */
CNavArea *FindFirstAreaInDirection(const float *start, int dir, float range, float beneathLimit, CBaseEntity *traceIgnore, float *closePos)
{
    CNavArea *area = NULL;
    vec3_t pos;
    VectorCopy(start, pos);
    int end = (xreal)range * (float)(1.0f / GenerationStepSize) + 0.5f;
    for (int i = 1; i <= end; i++) {
        TraceResult result;
        AddDirectionVector(pos, dir, GenerationStepSize);
        NavTraceLine(start, pos, traceIgnore ? ENT(traceIgnore->pev) : NULL, &result);
        if (result.flFraction != 1.0f) break;
        area = CNavAreaGrid_GetNavArea(&TheNavAreaGrid, pos, beneathLimit);
        if (area) {
            if (closePos) {
                vec3_t flat = {pos[0], pos[1], 0};
                closePos[0] = pos[0];
                closePos[1] = pos[1];
                closePos[2] = CNavArea_GetZ(area, flat);
            }
            break;
        }
    }
    return area;
}

/* 17C5B0: BuildLadders - find the ladders of the map and the areas at their ends */
static inline CBaseEntity *FindLadder(edict_t *start)
{
    edict_t *ed = g_engfuncs.pfnFindEntityByString(start, "classname", "func_ladder");
    return ed && g_engfuncs.pfnEntOffsetOfPEntity(ed) ? PRIVATE(ed) : NULL;
}
static inline bool IsClear(const float *from, const float *to, CBaseEntity *ladder)
{
    TraceResult result;
    NavTraceLine(from, to, ENT(ladder->pev), &result);
    return result.flFraction == 1.0f && !result.fStartSolid;
}
static inline int DirectionLeft(int dir) { return dir == NORTH ? WEST : dir == SOUTH ? EAST : dir == WEST ? SOUTH : NORTH; }
static inline int DirectionRight(int dir) { return dir == NORTH ? EAST : dir == SOUTH ? WEST : dir == EAST ? SOUTH : NORTH; }
static inline CNavArea *AreaAtTop(CNavLadder *ladder, const float *start, int dir, float range)
{
    CNavArea *area = FindFirstAreaInDirection(start, dir, range, 120.0f, ladder->m_entity, NULL);
    return area == ladder->m_bottomArea ? NULL : area;      /* that cannot be right */
}

/* the free end of the ladder: move it along until there is room in front of it */
static inline void AdjustEnd(CNavLadder *ladder, float *end, const float *along, float length, float sign)
{
    const float minLadderClearance = 32.0f, inc = 10.0f;
    float t = 0;
    for (xreal exact = 0; exact <= length; exact = (xreal)t + inc, t = exact) {
        vec3_t on, out;
        float z = along[2] * t;
        VectorSet(on, (xreal)along[0] * t * sign + end[0], (xreal)along[1] * t * sign + end[1], (xreal)z * sign + end[2]);
        VectorCopy(on, out);
        AddDirectionVector(out, ladder->m_dir, minLadderClearance);
        if (IsClear(on, out, ladder->m_entity)) {
            VectorCopy(on, end);
            break;
        }
    }
}

void BuildLadders(void)
{
    vec3_t from, to, along, out, close;
    DestroyLadders();
    for (CBaseEntity *entity = FindLadder(NULL); entity; entity = FindLadder(ENT(entity->pev))) {
        if (!ENT(entity->pev) || !g_engfuncs.pfnEntOffsetOfPEntity(ENT(entity->pev))) break;
        CNavLadder *ladder = malloc(sizeof(CNavLadder));
        if (ladder) {
            ladder->m_topForwardArea = ladder->m_topLeftArea = ladder->m_topRightArea = ladder->m_topBehindArea = ladder->m_bottomArea = NULL;
        }
        ladder->m_entity = entity;
        const entvars_t *pev = entity->pev;
        ladder->m_top[0] = ((xreal)pev->absmax[0] + pev->absmin[0]) * 0.5f;
        ladder->m_top[1] = ((xreal)pev->absmax[1] + pev->absmin[1]) * 0.5f;
        ladder->m_top[2] = pev->absmax[2];
        VectorSet(ladder->m_bottom, ladder->m_top[0], ladder->m_top[1], pev->absmin[2]);

        /* its facing: across the thin side, towards the side where we can climb */
        const float inset = 25.0f;
        if ((xreal)pev->absmax[1] - pev->absmin[1] < (xreal)pev->absmax[0] - pev->absmin[0]) {
            VectorSet(from, ladder->m_bottom[0], ladder->m_bottom[1] + inset, ladder->m_bottom[2] + inset);
            VectorSet(to, ladder->m_top[0], ladder->m_top[1] + inset, ladder->m_top[2] - inset);
            ladder->m_dir = IsClear(from, to, entity) ? SOUTH : NORTH;
        } else {
            VectorSet(from, ladder->m_bottom[0] + inset, ladder->m_bottom[1], ladder->m_bottom[2] + inset);
            VectorSet(to, ladder->m_top[0] + inset, ladder->m_top[1], ladder->m_top[2] - inset);
            ladder->m_dir = IsClear(from, to, entity) ? EAST : WEST;
        }

        VectorSubtract(ladder->m_top, ladder->m_bottom, along);
        float length = Vector_NormalizeInPlace(along);
        AdjustEnd(ladder, ladder->m_bottom, along, length, 1.0f);
        AdjustEnd(ladder, ladder->m_top, along, length, -1.0f);
        ladder->m_length = Distance(ladder->m_top, ladder->m_bottom);
        DirectionToVector2D(ladder->m_dir, ladder->m_dirVector);

        /* the area at the bottom */
        VectorSet(out, ladder->m_bottom[0], ladder->m_bottom[1], ladder->m_bottom[2] + 25.0f);
        AddDirectionVector(out, ladder->m_dir, 16.0f);
        ladder->m_bottomArea = CNavAreaGrid_GetNearestNavArea(&TheNavAreaGrid, out, true);
        if (!ladder->m_bottomArea) g_engfuncs.pfnAlertMessage(at_console, "ERROR: Unconnected ladder bottom at ( %g, %g, %g )\n", ladder->m_bottom[0], ladder->m_bottom[1], ladder->m_bottom[2]);
        else PtrVector_PushBack(Ladders(ladder->m_bottomArea, LADDER_UP), ladder);

        /* the areas around the top */
        VectorSet(out, ladder->m_top[0], ladder->m_top[1], ladder->m_top[2] + 25.0f);
        AddDirectionVector(out, ladder->m_dir, 16.0f);
        ladder->m_topForwardArea = AreaAtTop(ladder, out, OppositeDirection(ladder->m_dir), 75.0f);
        ladder->m_topLeftArea = AreaAtTop(ladder, out, DirectionLeft(ladder->m_dir), 75.0f);
        ladder->m_topRightArea = AreaAtTop(ladder, out, DirectionRight(ladder->m_dir), 75.0f);
        ladder->m_topBehindArea = AreaAtTop(ladder, out, ladder->m_dir, 150.0f);
        if (!ladder->m_topForwardArea && !ladder->m_topLeftArea && !ladder->m_topRightArea)
            g_engfuncs.pfnAlertMessage(at_console, "ERROR: Unconnected ladder top at ( %g, %g, %g )\n", ladder->m_top[0], ladder->m_top[1], ladder->m_top[2]);
        CNavArea *topArea[4] = {ladder->m_topForwardArea, ladder->m_topLeftArea, ladder->m_topRightArea, ladder->m_topBehindArea};
        for (int i = 0; i < 4; i++)
            if (topArea[i]) PtrVector_PushBack(Ladders(topArea[i], LADDER_DOWN), ladder);

        /* the top is at the height of the highest of them */
        float topZ = -99999.9f;
        bool topAdjusted = false;
        for (int i = 0; i < 4; i++) {
            if (!topArea[i]) continue;
            CNavArea_GetClosestPointOnArea(topArea[i], ladder->m_top, close);
            if (topZ < close[2]) {
                topZ = close[2];
                topAdjusted = true;
            }
        }
        if (topAdjusted) ladder->m_top[2] = topZ;

        /* does it end above the floor? */
        ladder->m_isDangling = false;
        if (ladder->m_bottomArea) {
            CNavArea_GetClosestPointOnArea(ladder->m_bottomArea, ladder->m_bottom, close);
            if (ladder->m_bottom[2] - close[2] > 72.0f) ladder->m_isDangling = true;
        }
        PtrVector_PushBack(&TheNavLadderList, ladder);
    }
    NavConnCacheBuild();                               /* the mesh is final now (p3: docs/bot_cost.md) */
}
