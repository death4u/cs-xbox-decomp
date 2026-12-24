/* static_ctors_c2.c - the game's C++ dynamic initialisers (__xc_a..__xc_z, 0x23C800-0x23F330) that tools/gen_relocs.py
 * could not read from their code (agent p4).  plat_run_static_ctors() calls them in table order.  The destructors
 * they register with atexit are left out on the Vita (the game never returns; as for the other static constructors):
 * CTOR_ATEXIT registers them in the test image only, where the log is compared with the original's. */
#include <stdint.h>
typedef unsigned char byte;
#define GLOBAL(type, name) extern type name
#ifdef DECOMP_TEST
int atexit(void (*fn)(void));
#define CTOR_ATEXIT(fn) atexit(fn)
#else
#define CTOR_ATEXIT(fn) ((void)0)
#endif
#ifdef XREAL_X87
typedef long double xreal;
#else
typedef double xreal;
#endif
void *malloc(unsigned size);
void *memcpy(void *to, const void *from, unsigned n);
int QueryPerformanceFrequency(int64_t *frequency);
void *XMemAlloc(unsigned size, unsigned attributes);
typedef struct { int count, capacity; void **data; } P4Dar;
void Dar_ensureCapacity(void *self, int wantedCapacity);          /* 0B52B0 (ebx, eax) */
void App_init(void *self);                                         /* 109530 (ecx) */
void *StdString_Assign(void *self, const char *text, unsigned length);   /* 012FB0 (ecx, stack) */
void *MStr_ConstructEmpty(void *s);                                /* 0147D0 (ecx) */
void *CXBFont_Construct(void *self);                               /* 0B9180 */
void *ExportPrecacheList_Construct(void *self);                    /* 0C4AC0 */
void *GameSession_Construct(void *self);                           /* 0E96C0 */
void *XOnline_Construct(void *self);                               /* 0F30F0 */
void *LiveBrowser_Construct(void *self);                           /* 0F2A40 */
void *Leaderboard_Construct(void *self);                           /* 0F7780 */
void *LivePlayersList_Construct(void *self);                       /* 0FE6C0 */
void *CUtlSymbolTable_Construct(void *self, int initSize, byte caseInsensitive, int growSize);   /* 115C70 (esi, eax, cl, stack) */
void *CFileCache_Construct(void *self);                            /* 114440 */
void *GpuMemSlot_Construct(void *self);                            /* 0B1300 (ecx) */
/* the destructors the originals register (test image only: the originals) */
void p4o_dtor_23F570(void), p4o_dtor_23F590(void), p4o_dtor_23F620(void), p4o_dtor_23F700(void), p4o_dtor_23F740(void),
     p4o_dtor_23F780(void), p4o_dtor_23F7C0(void), p4o_dtor_23F810(void), p4o_dtor_23F820(void), p4o_dtor_23F940(void),
     p4o_dtor_23F960(void), p4o_dtor_23F980(void), p4o_dtor_23FD30(void), p4o_dtor_23FD40(void), p4o_dtor_23FD50(void),
     p4o_dtor_23FD60(void), p4o_dtor_23FD80(void), p4o_dtor_23FDA0(void), p4o_dtor_23FDB0(void);

GLOBAL(byte, g_frameTimer[0x1C]);              /* 552D08 - a performance-counter stopwatch (secondsPerTick first) */
GLOBAL(byte, g_ProfileState[]);                /* 552F78 */
GLOBAL(const byte, g_DefaultProfile[]);        /* 3288E8 */
GLOBAL(void *, xgl_modelviewStack);            /* 382070 - xgl_matrixStack_t, its matrices first */
GLOBAL(void *, xgl_projectionStack);           /* 38207C */
typedef struct { int id; const char *name; unsigned peak, usage; int total, count; byte slots[100][0x24]; } P4GpuMemCategory;
GLOBAL(P4GpuMemCategory, g_GpuMem[3]);         /* 3820D0 */
GLOBAL(P4Dar, staticFontInfoDar);              /* 553844 */
GLOBAL(byte, g_VGuiApp[]);                     /* 384B58 - the vgui App (vftable, Dars at +8 and +1D0) */
GLOBAL(void *, App_vftable[]);                 /* 33A4A0 */
GLOBAL(byte, g_LangKeysSuffix[0x1C]);          /* 384DDC */
GLOBAL(byte, g_LangTextsPrefix[0x1C]);         /* 384DF8 */
GLOBAL(byte, g_LangTextsSuffix[0x1C]);         /* 384E14 */
GLOBAL(byte, g_LangFileSuffix[0x1C]);          /* 384E30 */
GLOBAL(byte, g_HudFont[]);                     /* 553868 */
GLOBAL(byte, g_Font553930[]);                  /* 553930 */
GLOBAL(byte *, g_PieFreeBuffers[2]);           /* 553ED0 */
GLOBAL(byte, g_String385394[0x1C]);            /* 385394 */
GLOBAL(int, g_ExportPrecacheList[]);           /* 553E78 */
GLOBAL(byte, g_bCacheReady552D68);             /* 552D68 - CacheCopy { byte done, started; void *thread; stopwatch } */
GLOBAL(byte, g_Stopwatch552D90[0x1C]);         /* 552D90 */
GLOBAL(byte, g_DelayedMenuTime[0x1C]);         /* 552E48 */
GLOBAL(byte, g_BuyMenuButtonTime[0x1C]);       /* 552E68 */
GLOBAL(char, g_GameSession[]);                 /* 554208 */
GLOBAL(byte, g_XOnline5616D0[]);               /* 5616D0 */
GLOBAL(byte, g_LiveMatch[]);                   /* 556E18 */
GLOBAL(byte, g_XObj5590A8[]);                  /* 5590A8 */
GLOBAL(char, g_LivePlayerName[]);              /* 561AA8 */
GLOBAL(P4Dar, g_FontPlatDar);                  /* 5620A8 */
GLOBAL(byte, g_CacheSymbols[]);                /* 562118 */
GLOBAL(byte, g_FileCache[]);                   /* 562148 */
GLOBAL(void *, g_GlassPanes[40][40][40]);      /* 57F0A8 */

/* a stopwatch's seconds per performance-counter tick */
static inline void Stopwatch_Init(void *sw)
{
    int64_t frequency;
    QueryPerformanceFrequency(&frequency);
    *(float *)sw = (xreal)1.0f / (xreal)frequency;
}

/* 23C880: FrameTimer_StaticInit */
void FrameTimer_StaticInit(void) { Stopwatch_Init(g_frameTimer); }

/* 23C8A0: ProfileState_StaticInit - the profile starts as the default one */
void ProfileState_StaticInit(void) { memcpy(g_ProfileState, g_DefaultProfile, 0x152); }

/* 23C910: XGL_ModelviewStack_StaticInit - room for two matrices */
void XGL_ModelviewStack_StaticInit(void)
{
    xgl_modelviewStack = malloc(0x80);
    CTOR_ATEXIT(p4o_dtor_23F570);
}

/* 23C930: XGL_ProjectionStack_StaticInit - room for one matrix */
void XGL_ProjectionStack_StaticInit(void)
{
    xgl_projectionStack = malloc(0x40);
    CTOR_ATEXIT(p4o_dtor_23F590);
}

/* 23CA90: GpuMem_StaticInit - the three categories of gpu_mem_report (the first one's name stays empty) */
void GpuMem_StaticInit(void)
{
    int i;
    for (i = 0; i < 100; i++) GpuMemSlot_Construct(g_GpuMem[0].slots[i]);
    g_GpuMem[1].id = 1;
    g_GpuMem[1].name = "CreateTexture";
    g_GpuMem[1].peak = g_GpuMem[1].usage = 0;
    g_GpuMem[1].total = g_GpuMem[1].count = 0;
    for (i = 0; i < 100; i++) GpuMemSlot_Construct(g_GpuMem[1].slots[i]);
    g_GpuMem[2].id = 2;
    g_GpuMem[2].name = "CreateCompressedTexture";
    g_GpuMem[2].peak = g_GpuMem[2].usage = 0;
    g_GpuMem[2].total = g_GpuMem[2].count = 0;
    for (i = 0; i < 100; i++) GpuMemSlot_Construct(g_GpuMem[2].slots[i]);
    CTOR_ATEXIT(p4o_dtor_23F620);
}

/* 23CBD0: StaticFontInfoDar_StaticInit */
void StaticFontInfoDar_StaticInit(void) { Dar_ensureCapacity(&staticFontInfoDar, 4); }

/* 23CBF0: VGuiApp_StaticInit - App's constructor: its two Dars, App::init, the vftable */
void VGuiApp_StaticInit(void)
{
    P4Dar *second = (P4Dar *)(g_VGuiApp + 0x1D0);
    Dar_ensureCapacity(g_VGuiApp + 8, 4);
    second->count = 0;
    second->capacity = 0;
    second->data = 0;
    Dar_ensureCapacity(second, 4);
    App_init(g_VGuiApp);
    *(void ***)g_VGuiApp = App_vftable;
}

/* 23CCA0: LangKeysSuffix_StaticInit */
void LangKeysSuffix_StaticInit(void)
{
    StdString_Assign(g_LangKeysSuffix, "LocBase.txt", 11);
    CTOR_ATEXIT(p4o_dtor_23F700);
}

/* 23CCC0: LangTextsPrefix_StaticInit */
void LangTextsPrefix_StaticInit(void)
{
    StdString_Assign(g_LangTextsPrefix, "Loc", 3);
    CTOR_ATEXIT(p4o_dtor_23F740);
}

/* 23CCE0: LangTextsSuffix_StaticInit */
void LangTextsSuffix_StaticInit(void)
{
    StdString_Assign(g_LangTextsSuffix, ".txt", 4);
    CTOR_ATEXIT(p4o_dtor_23F780);
}

/* 23CD00: LangFileSuffix_StaticInit */
void LangFileSuffix_StaticInit(void)
{
    StdString_Assign(g_LangFileSuffix, "\\resource\\", 10);
    CTOR_ATEXIT(p4o_dtor_23F7C0);
}

/* 23CD40: HudFont_StaticInit */
void HudFont_StaticInit(void)
{
    CXBFont_Construct(g_HudFont);
    CTOR_ATEXIT(p4o_dtor_23F810);
}

/* 23CD60: Font553930_StaticInit */
void Font553930_StaticInit(void)
{
    CXBFont_Construct(g_Font553930);
    CTOR_ATEXIT(p4o_dtor_23F820);
}

/* 23CDC0: PieFreeBuffers_StaticInit - two 1 MB buffers (XMemAlloc attributes BC800000h) */
void PieFreeBuffers_StaticInit(void)
{
    g_PieFreeBuffers[0] = XMemAlloc(0x104000, 0xBC800000);
    g_PieFreeBuffers[1] = XMemAlloc(0x104000, 0xBC800000);
}

/* 23CDF0: String385394_StaticInit - an empty std::string (an array of one) */
void String385394_StaticInit(void)
{
    MStr_ConstructEmpty(g_String385394);
    CTOR_ATEXIT(p4o_dtor_23F940);
}

/* 23CE40: ExportPrecacheList_StaticInit */
void ExportPrecacheList_StaticInit(void)
{
    ExportPrecacheList_Construct(g_ExportPrecacheList);
    CTOR_ATEXIT(p4o_dtor_23F960);
}

/* 23CE80: CacheCopy_StaticInit - nothing to copy until a copy starts (done), its stopwatch */
void CacheCopy_StaticInit(void)
{
    int64_t frequency;
    byte *cc = &g_bCacheReady552D68;
    QueryPerformanceFrequency(&frequency);
    cc[0] = 1;
    cc[1] = 0;
    *(void **)(cc + 4) = 0;
    *(float *)(cc + 8) = (xreal)1.0f / (xreal)frequency;
    CTOR_ATEXIT(p4o_dtor_23F980);
}

/* 23CEC0: Stopwatch552D90_StaticInit */
void Stopwatch552D90_StaticInit(void) { Stopwatch_Init(g_Stopwatch552D90); }
/* 23CEF0: DelayedMenuTime_StaticInit */
void DelayedMenuTime_StaticInit(void) { Stopwatch_Init(g_DelayedMenuTime); }
/* 23CF10: BuyMenuButtonTime_StaticInit */
void BuyMenuButtonTime_StaticInit(void) { Stopwatch_Init(g_BuyMenuButtonTime); }

/* 23CF30: GameSession_StaticInit */
void GameSession_StaticInit(void)
{
    GameSession_Construct(g_GameSession);
    CTOR_ATEXIT(p4o_dtor_23FD30);
}

/* 23CF50: XOnline_StaticInit */
void XOnline_StaticInit(void)
{
    XOnline_Construct(g_XOnline5616D0);
    CTOR_ATEXIT(p4o_dtor_23FD40);
}

/* 23CF70: LiveMatch_StaticInit */
void LiveMatch_StaticInit(void)
{
    LiveBrowser_Construct(g_LiveMatch);
    CTOR_ATEXIT(p4o_dtor_23FD50);
}

/* 23CF90: Leaderboard_StaticInit */
void Leaderboard_StaticInit(void)
{
    Leaderboard_Construct(g_XObj5590A8);
    CTOR_ATEXIT(p4o_dtor_23FD60);
}

/* 23CFD0: LivePlayersList_StaticInit */
void LivePlayersList_StaticInit(void)
{
    LivePlayersList_Construct(g_LivePlayerName);
    CTOR_ATEXIT(p4o_dtor_23FD80);
}

/* 23D110: FontPlatDar_StaticInit */
void FontPlatDar_StaticInit(void) { Dar_ensureCapacity(&g_FontPlatDar, 4); }

/* 23D170: CacheSymbols_StaticInit - case-insensitive, 512 to start with */
void CacheSymbols_StaticInit(void)
{
    CUtlSymbolTable_Construct(g_CacheSymbols, 0x200, 1, 0);
    CTOR_ATEXIT(p4o_dtor_23FDA0);
}

/* 23D1A0: FileCache_StaticInit */
void FileCache_StaticInit(void)
{
    CFileCache_Construct(g_FileCache);
    CTOR_ATEXIT(p4o_dtor_23FDB0);
}

/* 23F270: GlassPanes_StaticInit - no glass pane particles yet */
void GlassPanes_StaticInit(void)
{
    int i, j, k;
    for (i = 0; i < 40; i++)
        for (j = 0; j < 40; j++)
            for (k = 0; k < 40; k++)
                g_GlassPanes[i][k][j] = 0;
}
