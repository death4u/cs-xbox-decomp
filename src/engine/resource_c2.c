/* resource_c2.c - packed resources: .xpr files, on the disc or in the archive of the language */
#include "resource_c2.h"
typedef struct { char m_x0[0x120]; void *file; } CLangArchive;
GLOBAL(CLangArchive **, g_pLangFile);           /* 552744 */
byte CLangArchive_OpenFile(CLangArchive *self, const char *name);
int CLangArchive_Read(CLangArchive *self, void *output, int size);
void CLangFile_Close(CLangArchive **self);
void *CreateFileA(const char *name, unsigned access, int share, void *security, int creation, int flags, void *template);
int ReadFile(void *file, void *buffer, int size, int *read, void *overlapped);
int CloseHandle_xb(void *handle);
void LogCacheTree(const char *fullPath, const char *name);
void X_GpuMemAlloc(void *memory, const char *file, int line, int category, unsigned size);
void X_GpuMemFree(void *memory, unsigned size, int category);
void Sys_Error(const char *format, ...);
char *strchr(const char *, int);
/* the engine's textures (gltextures[]) point to the one that is in a resource, while it is loaded */
void GL_AttachXboxTexture(const CXBPackedResource *resource, const XBRESOURCE *tag);
void GL_DetachXboxTexture(const char *name);
void ResourceTags_Sort(XBRESOURCE *first, XBRESOURCE *last, int ideal);
XBRESOURCE *ResourceTags_LowerBound(XBRESOURCE *first, XBRESOURCE *last, const char *const *name);
void NameMap_Destruct(StdTree *self);
void UnusedMap_Destruct(StdTree *self);

/* 0C7510: CXBPackedResource_GetData */
D3DResource *CXBPackedResource_GetData(const CXBPackedResource *self, const char *name)
{
    XBRESOURCE *tag, *end;
    if (!self->m_pResourceTags || !name) return NULL;
    end = self->m_pResourceTags + self->m_dwNumResourceTags;
    tag = ResourceTags_LowerBound(self->m_pResourceTags, end, &name);
    if (tag == end || stricmp(name, tag->name)) return NULL;
    return (D3DResource *)(self->m_pSysMemData + tag->offset);
}

enum { XPR0_MAGIC = 0x30525058, XPR1_MAGIC = 0x31525058 };             /* "XPR0", and "XPR1" with a table of names */
typedef struct { unsigned magic, totalSize, headerSize; } XPR_HEADER;

/* sizes from the header of the file, and the memory for its two parts */
static void CXBPackedResource_Allocate(CXBPackedResource *self, const XPR_HEADER *header, unsigned bufferSize, const char *name, byte *buffer, int line)
{
    self->m_dwSysMemDataSize = header->headerSize - sizeof(XPR_HEADER);
    self->m_dwVidMemDataSize = header->totalSize - header->headerSize;
    self->m_bCallerMemory = bufferSize && bufferSize >= self->m_dwVidMemDataSize;
    if (bufferSize && !self->m_bCallerMemory) Sys_Error("Cached pie menu doesn't fit!\n'%s'\n%u < %u\n", name, bufferSize, self->m_dwVidMemDataSize);
    self->m_pSysMemData = malloc(self->m_dwSysMemDataSize);
    self->m_pVidMemData = self->m_bCallerMemory ? buffer : XMemAlloc(self->m_dwVidMemDataSize, 0xBC800000);
    if (!self->m_bCallerMemory) X_GpuMemAlloc(self->m_pVidMemData, "\\Counter-Strike XBox\\GOLDSRC-XBOX\\xbox_cz\\xbresource.cpp", line, 0, self->m_dwVidMemDataSize);
}

/* 0C7580: CXBPackedResource_Create - 0, or an error code; buffer: memory for the texels (bufferSize 0: allocate it) */
int CXBPackedResource_Create(CXBPackedResource *self, unsigned bufferSize, const char *name, byte *buffer, int tagCount, XBRESOURCE *tags)
{
    enum { E_FAIL_ = (int)0x80004005, E_INVALIDARG_ = (int)0x80070057 };
    XPR_HEADER header;
    byte hasNames;
    if (g_pLangFile && CLangArchive_OpenFile(*g_pLangFile, name)) {
        CLangArchive_Read(*g_pLangFile, &header, sizeof header);
        if (header.magic != XPR0_MAGIC && header.magic != XPR1_MAGIC) {
            CLangFile_Close(g_pLangFile);
            return E_INVALIDARG_;
        }
        hasNames = header.magic == XPR1_MAGIC;
        CXBPackedResource_Allocate(self, &header, bufferSize, name, buffer, 206);
        CLangArchive_Read(*g_pLangFile, self->m_pSysMemData, self->m_dwSysMemDataSize);
        CLangArchive_Read(*g_pLangFile, self->m_pVidMemData, self->m_dwVidMemDataSize);
        CLangFile_Close(g_pLangFile);
    } else {
        int read;
        void *file = CreateFileA(name, 0x80000000, 1, NULL, OPEN_EXISTING_, 1, NULL);
        if (file == INVALID_HANDLE_VALUE_) {
            LogCacheTree(NULL, name);
            return E_FAIL_;
        }
        LogCacheTree(name, name);
        ReadFile(file, &header, sizeof header, &read, NULL);
        if (header.magic != XPR0_MAGIC && header.magic != XPR1_MAGIC) {
            CloseHandle_xb(file);
            return E_INVALIDARG_;
        }
        hasNames = header.magic == XPR1_MAGIC;
        CXBPackedResource_Allocate(self, &header, bufferSize, name, buffer, 274);
        ReadFile(file, self->m_pSysMemData, self->m_dwSysMemDataSize, &read, NULL);
        ReadFile(file, self->m_pVidMemData, self->m_dwVidMemDataSize, &read, NULL);
        CloseHandle_xb(file);
    }
    if (hasNames) {
        /* the names are offsets into the headers: make pointers */
        unsigned i;
        self->m_pResourceTags = (XBRESOURCE *)(self->m_pSysMemData + 4);
        self->m_dwNumResourceTags = *(int *)self->m_pSysMemData;
        for (i = 0; i < (unsigned)self->m_dwNumResourceTags; i++) self->m_pResourceTags[i].name += (unsigned)self->m_pSysMemData;
    }
    if (tagCount || tags) {
        self->m_pResourceTags = tags;
        self->m_dwNumResourceTags = tagCount;
    }
    ResourceTags_Sort(self->m_pResourceTags, self->m_pResourceTags + self->m_dwNumResourceTags, self->m_dwNumResourceTags);
    return 0;
}

/* 0C7500: CXBPackedResource_Destruct */
void CXBPackedResource_Destruct(CXBPackedResource *self)
{
    CXBPackedResource_Destroy(self);
}

/* 0C78A0: CXBPackedResource_Destroy */
void CXBPackedResource_Destroy(CXBPackedResource *self)
{
    int i;
    if (self->m_pResourceTags)
        for (i = 0; self->m_pResourceTags[i].name; i++) GL_DetachXboxTexture(self->m_pResourceTags[i].name);
    if (self->m_pSysMemData) free(self->m_pSysMemData);
    self->m_pSysMemData = NULL;
    self->m_dwSysMemDataSize = 0;
    if (self->m_pVidMemData && !self->m_bCallerMemory) {
        XMemFree(self->m_pVidMemData, 0xA1800000);
        X_GpuMemFree(self->m_pVidMemData, self->m_dwVidMemDataSize, 0);
    }
    self->m_pVidMemData = NULL;
    self->m_dwVidMemDataSize = 0;
    self->m_pResourceTags = NULL;
    self->m_dwNumResourceTags = 0;
}

/* --- the loaded resources */
/* 0C4AC0: ExportPrecacheList_Construct */
ExportPrecacheList *ExportPrecacheList_Construct(ExportPrecacheList *self)
{
    NameMap_Construct(&self->m_x8);
    NameMap_Construct(&self->m_x14);
    NameMap_Construct(&self->resources);
    NameMap_Construct(&self->m_x2C);
    self->models.begin = self->models.end = self->models.capacity = NULL;
    self->items.begin = self->items.end = self->items.capacity = NULL;
    self->m_x0 = 0;
    self->m_x4 = 0;
    return self;
}

static void StringVector_Destruct(StringVector *self)
{
    if (self->begin) free(self->begin);
    self->begin = self->end = self->capacity = NULL;
}

/* 0C51B0: ExportPrecacheList_Destruct */
void ExportPrecacheList_Destruct(ExportPrecacheList *self)
{
    StringVector_Destruct(&self->items);
    StringVector_Destruct(&self->models);
    NameMap_Destruct(&self->m_x2C);
    NameMap_Destruct(&self->resources);
    UnusedMap_Destruct(&self->m_x14);
    UnusedMap_Destruct(&self->m_x8);
}

/* 0C4C20: ExportPrecacheList_Find - a texture (one more reference to it); blanks in the name are underscores in the files */
D3DResource *ExportPrecacheList_Find(ExportPrecacheList *self, const char *name)
{
    char key[256];
    char *blank;
    NameMapNode *node;
    if (!self->resources.size) return NULL;
    strncpy(key, name, 255);                    /* sic: not terminated if longer */
    for (blank = strchr(key, ' '); blank; blank = strchr(blank, ' ')) *blank = '_';
    for (node = NameMap_Begin(&self->resources); node != self->resources.head; NameMap_Increment(&node)) {
        CXBPackedResource *resource = node->value;
        D3DResource *texture = CXBPackedResource_GetData(resource, key);
        if (texture) {
            if ((texture->Common & 0xFFFF) == 1) D3DResource_Register(texture, resource->m_pVidMemData);
            return texture;
        }
    }
    return NULL;
}

/* 0C4D30: ExportPrecacheList_Free */
void ExportPrecacheList_Free(ExportPrecacheList *self, CXBPackedResource *resource)
{
    int stage;
    NameMapNode *node, *next;
    for (stage = 0; stage < 4; stage++) D3DDevice_ClearTexture(stage);
    for (node = NameMap_Begin(&self->resources); node != self->resources.head; NameMap_Increment(&node))
        if (node->value == resource) {
            CXBPackedResource_Destroy(resource);
            if (node->value) {
                CXBPackedResource_Destroy(node->value);
                free(node->value);
            }
            node = *NameMap_Erase(&self->resources, &next, node);       /* sic: the loop skips this one */
        }
}

/* 0C4E30: ExportPrecacheList_Unload */
void ExportPrecacheList_Unload(ExportPrecacheList *self, const char *fileName)
{
    NameMapNode *node;
    for (node = NameMap_Begin(&self->resources); node != self->resources.head; NameMap_Increment(&node))
        if (!stricmp(node->name, fileName)) {
            ExportPrecacheList_Free(self, node->value);
            return;
        }
}

/* 0C4E80: ExportPrecacheList_Load - NULL: there is no such file */
CXBPackedResource *ExportPrecacheList_Load(ExportPrecacheList *self, const char *fileName, byte *buffer, unsigned bufferSize)
{
    NameMapNode *node;
    CXBPackedResource *resource;
    NameMapPair value;
    NameMapResult added;
    int i;
    for (node = NameMap_Begin(&self->resources); node != self->resources.head; NameMap_Increment(&node))
        if (FStrEq(node->name, fileName)) return node->value;
    resource = malloc(sizeof *resource);
    if (resource) {
        resource->m_pSysMemData = resource->m_pVidMemData = NULL;
        resource->m_dwSysMemDataSize = resource->m_dwVidMemDataSize = 0;
        resource->m_pResourceTags = NULL;
        resource->m_dwNumResourceTags = 0;
        resource->m_bCallerMemory = FALSE;
    }
    if (CXBPackedResource_Create(resource, bufferSize, fileName, buffer, 0, NULL) < 0) {
        if (resource) {
            CXBPackedResource_Destroy(resource);
            free(resource);
        }
        return NULL;
    }
    value.name = strcpy_(malloc(strlen_(fileName) + 1), fileName);
    value.value = resource;
    GpuMemMap_Insert(&self->resources, &added, &value);
    if (resource->m_pResourceTags)
        for (i = 0; resource->m_pResourceTags[i].name; i++) GL_AttachXboxTexture(resource, &resource->m_pResourceTags[i]);
    return resource;
}

static void StringVector_AddUnique(StringVector *self, const char *text)
{
    char **p, *copy;
    if (self->begin && self->end - self->begin)
        for (p = self->begin; p != self->end; p++)
            if (FStrEq(*p, text)) return;
    copy = strcpy_(malloc(strlen_(text) + 1), text);
    if (self->begin && self->end - self->begin < self->capacity - self->begin) *self->end++ = copy;
    else PtrVector_InsertN(self, self->end, 1, &copy);
}

/* 0C4FD0: ExportPrecacheList_AddModel */
void ExportPrecacheList_AddModel(ExportPrecacheList *self, const char *name)
{
    StringVector_AddUnique(&self->models, name);
}

/* 0C50C0: ExportPrecacheList_Add */
void ExportPrecacheList_Add(ExportPrecacheList *self, const char *name)
{
    StringVector_AddUnique(&self->items, name);
}
