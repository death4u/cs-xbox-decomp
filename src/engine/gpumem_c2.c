/* gpumem_c2.c - book-keeping of the contiguous (GPU) memory, for the console command gpu_mem_report */
#include "gpumem_c2.h"
typedef struct { int format, type, usage, size, multiSample; unsigned width, height; } D3DSurfaceDesc;
enum { D3DFMT_DXT1 = 0xC, D3DFMT_DXT3 = 0xE, D3DFMT_DXT5 = 0xF };
void D3DTexture_GetLevelDesc(GpuTexture *texture, int level, D3DSurfaceDesc *desc);
void Con_Printf(const char *format, ...);
void qsort(void *base, unsigned count, unsigned width, int (*compare)(const GpuMemSlot *, const GpuMemSlot *));
static inline int IsCompressed(int format) { return format == D3DFMT_DXT1 || format == D3DFMT_DXT3 || format == D3DFMT_DXT5; }
static inline double MB(unsigned bytes) { return bytes * (1.0 / (1024 * 1024)); }

/* 0B1300: GpuMemSlot_Construct */
GpuMemSlot *GpuMemSlot_Construct(GpuMemSlot *self)
{
    GpuMemNode *head = GpuMemMap_BuyHead();
    self->blocks.head = head;
    head->isnil = 1;
    head->parent = head->left = head->right = head;
    self->blocks.size = 0;
    return self;
}

/* 0B1330: GpuMemSlot_Destruct */
void GpuMemSlot_Destruct(GpuMemSlot *self)
{
    GpuMemNode *head = self->blocks.head, *unused;
    GpuMemMap_EraseRange(&self->blocks, &unused, head->left, head);
    if (self->blocks.head) free(self->blocks.head);
    self->blocks.head = 0;
    self->blocks.size = 0;
}

/* 0B1370: GpuMemCategory_Destruct */
void GpuMemCategory_Destruct(GpuMemCategory *self)
{
    for (int i = GPUMEM_SLOTS - 1; i >= 0; i--) GpuMemSlot_Destruct(&self->slots[i]);
}

/* 0B1390: X_GpuMemAlloc */
void X_GpuMemAlloc(void *memory, const char *file, int line, int category, unsigned size)
{
    GpuMemCategory *c;
    GpuMemSlot *s;
    int i;
    for (c = g_GpuMem; c->id != category; )
        if (++c == g_GpuMem + GPUMEM_CATEGORIES) return;
    c->total++;
    c->count++;
    c->usage += size;
    if (c->usage > c->peak) c->peak = c->usage;
    for (i = 0; i < GPUMEM_SLOTS; i++) {
        s = &c->slots[i];
        if ((s->file == file && s->line == line) || !s->total) break;
    }
    if (i == GPUMEM_SLOTS) {
        Con_Printf("%s: Ran out of slots to add new allocator.\n", c->name);
        return;
    }
    s->total++;
    s->file = file;
    s->line = line;
    s->usage += size;
    s->count++;
    if (s->usage > s->peak) s->peak = s->usage;
    *GpuMemMap_At(&s->blocks, (const unsigned *)&memory) = size;
}

/* 0B14B0: X_GpuMemFree */
void X_GpuMemFree(void *memory, unsigned size, int category)
{
    GpuMemCategory *c;
    GpuMemNode *it, *first, *last, *node;
    for (c = g_GpuMem; c->id != category; )
        if (++c == g_GpuMem + GPUMEM_CATEGORIES) return;
    c->total++;
    c->count--;
    c->usage -= size;
    for (int i = 0; i < GPUMEM_SLOTS; i++) {
        GpuMemSlot *s = &c->slots[i];
        if (*GpuMemMap_Find(&s->blocks, &it, (const unsigned *)&memory) == s->blocks.head) continue;
        s->total++;
        s->count--;
        s->usage -= size;
        /* map::erase(key): the range of the equal keys */
        last = s->blocks.head;
        for (node = last->parent; !node->isnil; )
            if ((unsigned)memory < node->memory) last = node, node = node->left;
            else node = node->right;
        first = s->blocks.head;
        for (node = first->parent; !node->isnil; )
            if (node->memory < (unsigned)memory) node = node->right;
            else first = node, node = node->left;
        GpuMemMap_EraseRange(&s->blocks, &it, first, last);
        return;
    }
}

/* 0B1600: X_GpuMemSlotCompare - the biggest first */
int X_GpuMemSlotCompare(const GpuMemSlot *a, const GpuMemSlot *b)
{
    if (a->usage > b->usage) return -1;
    return a->usage < b->usage;
}

/* 0B1620: X_GpuMemReportCategory - the ten biggest users */
void X_GpuMemReportCategory(int category)
{
    GpuMemCategory *c = &g_GpuMem[category];
    Con_Printf("\n%s: Count: %d Cur: %d Peak: %.2fMB Usage: %.2fMB\n", c->name, c->total, c->count, MB(c->peak), MB(c->usage));
    qsort(c->slots, GPUMEM_SLOTS, sizeof(GpuMemSlot), X_GpuMemSlotCompare);
    for (int i = 0; i < 10 && c->slots[i].total; i++) {
        GpuMemSlot *s = &c->slots[i];
        Con_Printf("%s(%d): Count: %d Cur: %d Peak: %.2fMB Usage: %f.2MB\n", s->file, s->line, s->total, s->count, MB(s->peak), MB(s->usage));
    }
}

/* 0B1710: X_GpuMemReport_f */
void X_GpuMemReport_f(void)
{
    float peak = 0, usage = 0;
    for (int i = 0; i < GPUMEM_CATEGORIES; i++) {
        X_GpuMemReportCategory(i);
        usage += (double)g_GpuMem[i].usage;
        peak += (double)g_GpuMem[i].peak;
    }
    Con_Printf("Totals: Peak: %.2fMB Current: %.2fMB\n", peak * (1.0 / (1024 * 1024)), usage * (1.0 / (1024 * 1024)));
}

/* 0B17C0: X_GpuMemTextureAlloc */
void X_GpuMemTextureAlloc(GpuTexture *texture, const char *file, int line)
{
    D3DSurfaceDesc desc;
    unsigned size = 0;
    byte compressed = 0;
    for (unsigned i = 0; i < TEXTURE_LEVELS(texture); i++) {
        D3DTexture_GetLevelDesc(texture, i, &desc);
        if (i == 0 && IsCompressed(desc.format)) compressed = 1;
        size += desc.size;
    }
    X_GpuMemAlloc(texture, file, line, compressed ? GPUMEM_COMPRESSED_TEXTURE : GPUMEM_TEXTURE, size);
}

/* 0B1850: X_GpuMemTextureLevelAlloc */
void X_GpuMemTextureLevelAlloc(GpuTexture *texture, int level, const char *file, int line)
{
    D3DSurfaceDesc desc;
    D3DTexture_GetLevelDesc(texture, level, &desc);
    X_GpuMemAlloc(texture, file, line, IsCompressed(desc.format) ? GPUMEM_COMPRESSED_TEXTURE : GPUMEM_TEXTURE, desc.size);
}

/* 0B18B0: X_GpuMemTextureFree */
void X_GpuMemTextureFree(GpuTexture *texture)
{
    D3DSurfaceDesc desc;
    unsigned size = 0;
    byte compressed = 0;
    for (unsigned i = 0; i < TEXTURE_LEVELS(texture); i++) {
        D3DTexture_GetLevelDesc(texture, i, &desc);
        if (i == 0 && IsCompressed(desc.format)) compressed = 1;
        size += desc.size;
    }
    X_GpuMemFree(texture, size, compressed ? GPUMEM_COMPRESSED_TEXTURE : GPUMEM_TEXTURE);
}
