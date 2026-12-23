/* materials_c2.c: loads the material scripts of a map (see materials_c2.h) */
#include "materials_c2.h"
typedef struct { int fileofs, filelen; } lump_t;
#define MAX_MAP_TEXTURES 0x200
GLOBAL(char *, g_pMaterialFile);                 /* 552CBC: the rest of the script being parsed */
GLOBAL(int, g_nMapTextures);                     /* 552CCC */
GLOBAL(char, g_szMapTextures[MAX_MAP_TEXTURES][0x40]);   /* 549790 */
GLOBAL(byte *, g_pMapFile);                      /* 551790 */
GLOBAL(cvar_t *, mat_autocreate);                /* 552C54 */
GLOBAL(cvar_t *, mat_writeerrorfile);                    /* 552C58 */
GLOBAL(char, g_szMaterialError[]);               /* 5BEAB8 */
char PM_FindTextureType(char *name);
void COM_FileBase_cl(const char *in, char *out);
int fprintf(void *fp, const char *fmt, ...); void *fopen(const char *name, const char *mode); int fclose(void *fp);
int isdigit(int c); int vsprintf(char *, const char *, __builtin_va_list);
enum { MAT_CONCRETE = 1, MAT_METAL, MAT_DIRT, MAT_TILE, MAT_SLOSH, MAT_GLASS, MAT_SNOW, MAT_PAPER, MAT_GRASS, MAT_CUSTOM, MAT_GENERIC, MAT_WOOD, MAT_TYPES };

/* 1DB8B0: Material_GuessType - the default material of a texture, from the letter that sound/materials.txt gives it */
const char *Material_GuessType(const char *texture)
{
    char name[64];

    strcpy_(name, texture);
    switch (PM_FindTextureType(name)) {
    case 'W': return "wood";
    case 'X': return "paper";
    case 'C': return "concrete";
    case 'M': case 'V': return "metal";
    case 'N': return "snow";
    case 'D': return "dirt";
    case 'T': return "tile";
    case 'S': return "slosh";
    case 'Y': return "glass";
    }
    return "generic";
}

/* ---- the list ---- */
static inline material_t *NewMaterial(void)
{
    material_t *material = malloc(sizeof(material_t));

    if (material) {
        material->next = NULL;
        material->index = 0;
        material->info = NULL;
    }
    return material;
}

/* 1DB9F0: MaterialList_Add - a material without info at the end of the list */
bool_t MaterialList_Add(material_list_t *self, const char *name)
{
    material_t *material;

    if (self->count >= MAX_MATERIALS || FStrEq(name, ""))
        return FALSE;
    self->count++;
    material = NewMaterial();
    if (!self->head)
        self->head = material;
    else
        self->tail->next = material;
    material->index = self->count;
    strcpy_(material->name, name);
    self->tail = material;
    return TRUE;
}

/* 1DBAC0: MaterialList_Clear */
void MaterialList_Clear(material_list_t *self)
{
    material_t *material, *next;

    if (!self->head)
        return;
    for (material = self->head->next; material; material = next) {
        next = material->next;
        if (material->info)
            free(material->info);
        material->info = NULL;
        if (self->tail == material)
            self->tail = NULL;
        free(material);
        self->count--;
    }
    if (!self->head)
        return;
    if (self->head->info)
        free(self->head->info);
    self->head->info = NULL;
    if (self->head)
        free(self->head);
    self->head = NULL;
    self->count--;
}

static inline material_t *MaterialList_Find(const material_list_t *list, const char *name)
{
    material_t *material;

    for (material = list->head; material; material = material->next)
        if (stricmp(material->name, name) == 0)
            return material;
    return NULL;
}

/* 1DBF20: MaterialList_Merge - add copies of the materials of `from` that `to` does not have */
void MaterialList_Merge(const material_list_t *from, material_list_t *to)
{
    material_t *material;

    for (material = from->head; material; material = material->next) {
        if (MaterialList_Find(to, material->name) || !MaterialList_Add(to, material->name) || !to->tail)
            continue;
        to->tail->next = NULL;
        to->tail->info = NULL;
        to->tail->info = malloc(sizeof(material_info_t));
        memset(to->tail->info, 0, sizeof(material_info_t));
        memcpy(to->tail->info, material->info, sizeof(material_info_t));
    }
}

/* 1DBB40: Material_FromTrace - index of the material that was hit, -1 when it has none */
int Material_FromTrace(const pmtrace_t *tr, float *start, float *end)
{
    const char *texture = gEngfuncs.pEventAPI->EV_TraceTexture(tr->ent, start, end);
    material_t *material;
    char name[64];

    if (!texture)
        return -1;
    strcpy_(name, BaseTextureName(texture));
    material = MaterialList_Find(g_pMaterialList, name);
    return material ? material->index : -1;
}

/* ---- the textures of the map ---- */
/* 1DBC60: IsVisibleTexture - not one of the tool textures */
bool_t IsVisibleTexture(const char *name)
{
    static const char *const tools[] = {
        "aaatrigger", "invisible", "sky", "hint", "skip", "black", "white", "yellow", "red", "blue", "skip", "translucent", "fade", "fade2", "clip", "origin"
    };
    unsigned i;

    for (i = 0; i < sizeof(tools) / sizeof(tools[0]); i++)
        if (stricmp(name, tools[i]) == 0)
            return FALSE;
    return TRUE;
}

/* 1F68B0: IsMapTexture */
bool_t IsMapTexture(const char *name)
{
    int i;

    for (i = 0; i < g_nMapTextures; i++)
        if (FStrEq(name, g_szMapTextures[i]))
            return TRUE;
    return FALSE;
}

/* 1F6920: LoadMapTextureNames - from the texture lump of the map file at g_pMapFile */
void LoadMapTextureNames(const lump_t *lump)
{
    const int *miptexlump = (const int *)(g_pMapFile + lump->fileofs);   /* number of textures, then their offsets */
    int i;

    g_nMapTextures = 0;
    for (i = 0; i < miptexlump[0]; i++) {
        const char *texture = (const char *)miptexlump + miptexlump[1 + i];
        char *name;

        if (!texture)
            continue;
        name = malloc(strlen_(texture) + 1);
        strcpy_(name, BaseTextureName(texture));
        if (!IsMapTexture(name) && IsVisibleTexture(name) == TRUE) {
            strcpy_(g_szMapTextures[g_nMapTextures], name);
            g_nMapTextures++;
        }
        if (name)
            free(name);
    }
}

/* 1DBC10: Material_IsMissing */
bool_t Material_IsMissing(const char *texture)
{
    return IsVisibleTexture(texture) && !MaterialList_Find(g_pMaterialList, texture);
}

/* ---- the scripts ---- */
/* 1DD1D0: Material_Error - append a message to materials/<map>.error */
void Material_Error(const char *material, const char *format, ...)
{
    char map[32], path[256];
    __builtin_va_list argptr;
    void *fp;

    if (mat_writeerrorfile->value == 0)
        return;
    COM_FileBase_cl(gEngfuncs.pfnGetLevelName(), map);
    sprintf(path, "%s/materials/%s.error", gEngfuncs.pfnGetGameDirectory(), map);
    __builtin_va_start(argptr, format);
    vsprintf(g_szMaterialError, format, argptr);
    __builtin_va_end(argptr);
    fp = fopen(path, "a+");
    if (fp) {
        fprintf(fp, "%s: %s\n", material, g_szMaterialError);
        fclose(fp);
    }
}

/* 1DC2B0: Material_TypeFromName */
int Material_TypeFromName(const char *name)
{
    if (stricmp(name, "concrete") == 0) return MAT_CONCRETE;
    if (stricmp(name, "metal") == 0) return MAT_METAL;
    if (stricmp(name, "dirt") == 0) return MAT_DIRT;
    if (stricmp(name, "tile") == 0) return MAT_TILE;
    if (stricmp(name, "slosh") == 0) return MAT_SLOSH;
    if (stricmp(name, "glass") == 0) return MAT_GLASS;
    if (stricmp(name, "snow") == 0) return MAT_SNOW;
    if (stricmp(name, "paper") == 0) return MAT_PAPER;
    if (stricmp(name, "grass") == 0) return MAT_GRASS;
    if (stricmp(name, "custom") == 0) return MAT_CUSTOM;
    if (stricmp(name, "generic") == 0) return MAT_GENERIC;
    return stricmp(name, "wood") == 0 ? MAT_WOOD : MAT_GENERIC;
}

/* 1DC3D0: RenderModeFromName */
int RenderModeFromName(const char *name)
{
    static const char *const modes[] = { "kRenderNormal", "kRenderTransColor", "kRenderTransTexture", "kRenderGlow", "kRenderTransAlpha", "kRenderTransAdd" };
    int i;

    for (i = 0; i < 6; i++)
        if (stricmp(name, modes[i]) == 0)
            return i;
    return atoi(name);
}

/* the sections of a script and their keywords; both parsers below read them */
enum { KEY_INT, KEY_FLOAT, KEY_COLOR, KEY_RENDERMODE, KEY_SPRITE, KEY_NAME };
typedef struct { const char *name; int kind, offset; } mat_key_t;
#define KEY(name, kind, field) { name, kind, __builtin_offsetof(material_info_t, field) }
static const mat_key_t debrisKeys[] = {
    KEY("size", KEY_FLOAT, size), KEY("spritenum", KEY_INT, spriteNum), KEY("scalespeed", KEY_FLOAT, scaleSpeed), KEY("brightness", KEY_FLOAT, brightness),
    KEY("fadespeed", KEY_FLOAT, fadeSpeed), KEY("life", KEY_FLOAT, life), KEY("original_gravity", KEY_FLOAT, originalGravity),
    KEY("afterdamp_gravity", KEY_FLOAT, afterDampGravity), KEY("damp_vel_mod", KEY_FLOAT, dampVelMod), KEY("sprite", KEY_SPRITE, sprite),
    KEY("rendermode", KEY_RENDERMODE, renderMode), KEY("flags", KEY_INT, flags), KEY("afterdamp_flags", KEY_INT, afterDampFlags), KEY("velmod", KEY_FLOAT, velMod),
    KEY("color", KEY_COLOR, color), KEY("damping_time", KEY_FLOAT, dampingTime), KEY("allow", KEY_INT, allowDebris), { NULL }
};
static const mat_key_t smokeKeys[] = { KEY("allow", KEY_INT, allowSmoke), KEY("color", KEY_COLOR, smokeColor), { NULL } };
static const mat_key_t sparksKeys[] = { KEY("allow", KEY_INT, allowSparks), { NULL } };
static const mat_key_t impactsKeys[] = {
    KEY("allow", KEY_INT, allowImpacts), KEY("decalname", KEY_NAME, decalName), KEY("minscale", KEY_FLOAT, minScale), KEY("maxscale", KEY_FLOAT, maxScale),
    KEY("decalnum", KEY_INT, decalNum), KEY("randomflip", KEY_INT, randomFlip), { NULL }
};
static const struct { const char *name; const mat_key_t *keys; } sections[] = {
    { "debris", debrisKeys }, { "smoke", smokeKeys }, { "sparks", sparksKeys }, { "impacts", impactsKeys }
};
enum { PARSE_OK, PARSE_NO_BRACE, PARSE_UNKNOWN };

/* reads "{ keyword value ... }"; *data moves on, token is the last word read.  The original has this code written out for
 * every keyword, twice */
static int Material_ParseSection(char **data, char *token, const mat_key_t *keys, material_info_t *info, const char *spriteFormat)
{
    *data = gEngfuncs.COM_ParseFile(*data, token);
    if (stricmp(token, "{") != 0)
        return PARSE_NO_BRACE;
    for (;;) {
        const mat_key_t *key;
        byte *field;
        char sprite[64];
        int i;

        *data = gEngfuncs.COM_ParseFile(*data, token);
        if (stricmp(token, "}") == 0)
            return PARSE_OK;
        for (key = keys; key->name && stricmp(token, key->name) != 0; key++) ;
        if (!key->name)
            return PARSE_UNKNOWN;
        field = (byte *)info + key->offset;
        *data = gEngfuncs.COM_ParseFile(*data, token);
        switch (key->kind) {
        case KEY_INT: *(int *)field = atoi(token); break;
        case KEY_FLOAT: *(float *)field = atof(token); break;
        case KEY_RENDERMODE: *(int *)field = RenderModeFromName(token); break;
        case KEY_NAME: strcpy_((char *)field, token); break;
        case KEY_COLOR:
            ((float *)field)[0] = atof(token);
            for (i = 1; i < 3; i++) {
                *data = gEngfuncs.COM_ParseFile(*data, token);
                ((float *)field)[i] = atof(token);
            }
            break;
        case KEY_SPRITE:                         /* without the extension and the number of the variant */
            memset(sprite, 0, sizeof(sprite));
            COM_FileBase_cl(token, sprite);
            i = strlen_(sprite) - 1;
            if (isdigit(sprite[i]))
                sprite[i] = '\0';
            sprintf((char *)field, spriteFormat, sprite);
            break;
        }
    }
}

static char Material_TypeLetter(int type, material_info_t *info)
{
    static const char letters[MAT_TYPES] = { 0, 'C', 'M', 'D', 'T', 'S', 'Y', 'N', 'X', 'A', 'K', 0, 'W' };

    return type > 0 && type < MAT_TYPES && letters[type] ? letters[type] : PM_FindTextureType(info->name);
}

/* 1DC470: Material_LoadDefaults - materials/defaults/<type>.mat */
bool_t Material_LoadDefaults(int type, material_info_t *info)
{
    static const char *const names[MAT_TYPES] = { "", "concrete", "metal", "dirt", "tile", "slosh", "glass", "snow", "paper", "grass", "custom", "generic", "wood" };
    const char *name = type > 0 && type < MAT_TYPES ? names[type] : "";
    char path[128], token[1024];
    char *data;
    unsigned i;

    sprintf(path, "materials/defaults/%s.mat", name);
    data = (char *)gEngfuncs.COM_LoadFile(path, 5, NULL);
    if (!data)
        return FALSE;
    while ((data = gEngfuncs.COM_ParseFile(data, token)) != NULL) {
        for (i = 0; i < 4 && stricmp(token, sections[i].name) != 0; i++) ;
        if (i == 4)
            continue;
        switch (Material_ParseSection(&data, token, sections[i].keys, info, "sprites/%s.spr")) {
        case PARSE_NO_BRACE:
            (i == 0 ? gEngfuncs.Con_Printf : gEngfuncs.Con_DPrintf)("Error parsing material file %s. ( expected { )\n", name);
            return FALSE;
        case PARSE_UNKNOWN:
            (i == 0 ? gEngfuncs.Con_Printf : gEngfuncs.Con_DPrintf)("Error parsing material file %s. ( %s unknown )\n", name, token);
            return FALSE;
        }
    }
    info->type = Material_TypeLetter(type, info);
    gEngfuncs.COM_FreeFile(data);                /* NULL by now: the file stays in memory */
    return TRUE;
}

/* 1DD2A0: Material_Load - the block "[ ... ]" of one texture in the script at g_pMaterialFile */
bool_t Material_Load(material_list_t *list, const char *name)
{
    char token[1024], typeName[64];
    material_info_t *info;
    int type = 0, result;
    unsigned i;

    if (FStrEq(name, "")) {
        Material_Error(name, "Trying to load material with no name!");
        return FALSE;
    }
    if (!g_pMaterialFile) {
        Material_Error(name, "Couldn't find material (enable mat_autocreate to create it automatically)");
        return FALSE;
    }
    g_pMaterialFile = gEngfuncs.COM_ParseFile(g_pMaterialFile, token);
    if (!MaterialList_Add(g_pMaterialList, name)) {
        Material_Error(name, "Couldn't create material (God knows why)");
        return FALSE;
    }
    info = malloc(sizeof(material_info_t));
    g_pMaterialList->tail->info = info;
    memset(info, 0, sizeof(material_info_t));
    info->index = g_pMaterialList->count;
    strcpy_(info->name, name);
    while (g_pMaterialFile && stricmp(token, "]") != 0) {
        g_pMaterialFile = gEngfuncs.COM_ParseFile(g_pMaterialFile, token);
        if (stricmp(token, "material") == 0) {
            g_pMaterialFile = gEngfuncs.COM_ParseFile(g_pMaterialFile, token);
            if (stricmp(token, "{") != 0) {
                Material_Error(name, "expected { found %s", token);
                return FALSE;
            }
            for (;;) {
                g_pMaterialFile = gEngfuncs.COM_ParseFile(g_pMaterialFile, token);
                if (stricmp(token, "}") == 0)
                    break;
                if (stricmp(token, "type") != 0) {
                    Material_Error(name, "%s unknown", token);
                    return FALSE;
                }
                g_pMaterialFile = gEngfuncs.COM_ParseFile(g_pMaterialFile, token);
                strcpy_(typeName, token);
                type = Material_TypeFromName(typeName);
                Material_LoadDefaults(type, info);
            }
            continue;
        }
        for (i = 0; i < 4 && stricmp(token, sections[i].name) != 0; i++) ;
        if (i == 4)
            continue;
        result = Material_ParseSection(&g_pMaterialFile, token, sections[i].keys, info, "sprites/%s");
        if (result != PARSE_OK) {
            Material_Error(name, result == PARSE_NO_BRACE ? "expected { found %s" : "( %s unknown )", token);
            return FALSE;
        }
    }
    info->type = Material_TypeLetter(type, info);
    return TRUE;
}

/* 1DBDF0: Materials_ParseScript - the materials of the textures that the map uses */
void Materials_ParseScript(void)
{
    char token[1024];

    while (g_pMaterialFile) {
        char *name;

        g_pMaterialFile = gEngfuncs.COM_ParseFile(g_pMaterialFile, token);
        if (stricmp(token, "texture") != 0)
            continue;
        g_pMaterialFile = gEngfuncs.COM_ParseFile(g_pMaterialFile, token);
        name = malloc(strlen_(token) + 1);
        strcpy_(name, BaseTextureName(token));
        if (IsMapTexture(name) && !Material_Load(g_pMaterialList, token))
            Material_Error(token, "Couldn't Load Material\n");
        if (name)
            free(name);
    }
}

/* 1DBFE0: Materials_CreateScript - write materials/<map>.mat with the guessed types of all textures (mat_autocreate), read it */
void Materials_CreateScript(const char *map)
{
    char path[256];
    void *fp;
    int i;

    sprintf(path, "%s/materials/%s.mat", gEngfuncs.pfnGetGameDirectory(), map);
    fp = fopen(path, "w+");
    if (fp) {
        for (i = 0; i < g_nMapTextures; i++)
            if (Material_IsMissing(g_szMapTextures[i]) == TRUE) {
                fprintf(fp, "texture \"%s\"\n[\n\tmaterial\n\t{\n\t\ttype \"%s\"\n\t}\n]\n", g_szMapTextures[i], Material_GuessType(g_szMapTextures[i]));
                g_pMaterialList->created++;
            }
        fclose(fp);
    }
    sprintf(path, "materials/%s.mat", map);
    g_pMaterialFile = (char *)gEngfuncs.COM_LoadFile(path, 5, NULL);
}

void Mat_Reload_f(void);

/* 1DC0C0: Materials_LoadMap - materials/czero.mat holds the common ones, materials/<map>.mat goes first */
void Materials_LoadMap(void)
{
    material_list_t *common;
    char map[32], path[128];
    int length;
    byte *bsp;
    const char *level = gEngfuncs.pfnGetLevelName();

    if (!*level)
        return;
    gEngfuncs.pfnAddCommand("mat_reload", Mat_Reload_f);
    common = malloc(0x14);
    if (common) {
        common->count = 0;
        common->head = common->tail = NULL;
    }
    g_pMaterialList = common;
    g_pMaterialFile = (char *)gEngfuncs.COM_LoadFile("materials/czero.mat", 5, NULL);
    bsp = gEngfuncs.COM_LoadFile(gEngfuncs.pfnGetLevelName(), 5, &length);
    if (bsp) {
        g_pMapFile = bsp;
        LoadMapTextureNames((const lump_t *)(bsp + 4) + 2);      /* LUMP_TEXTURES */
        gEngfuncs.COM_FreeFile(bsp);
    }
    Materials_ParseScript();
    gEngfuncs.COM_FreeFile(g_pMaterialFile);
    g_pMaterialFile = NULL;
    COM_FileBase_cl(level, map);
    sprintf(path, "materials/%s.mat", map);
    g_pMaterialFile = (char *)gEngfuncs.COM_LoadFile(path, 5, NULL);
    if (!g_pMaterialFile && mat_autocreate->value == 1)
        Materials_CreateScript(map);
    g_pMaterialList = &g_Materials;
    MaterialList_Clear(&g_Materials);
    Materials_ParseScript();
    MaterialList_Merge(common, g_pMaterialList);
    gEngfuncs.COM_FreeFile(g_pMaterialFile);
    g_pMaterialFile = NULL;
    if (mat_autocreate->value == 1) {
        gEngfuncs.Con_DPrintf("--------------------------------------------\n%d Materials Loaded Successfully.\n%d New Materials Created.\n%d Materials Failed to Load.\n--------------------------------------------\n",
            g_pMaterialList->count, g_pMaterialList->created, g_nMapTextures - g_pMaterialList->count);
        gEngfuncs.Cvar_SetValue("mat_autocreate", 0);
    } else
        gEngfuncs.Con_DPrintf("--------------------------------------------\n%d Materials Loaded Successfully.\n%d Materials Failed to Load.\n--------------------------------------------\n",
            g_pMaterialList->count, g_nMapTextures - g_pMaterialList->count);
    if (common) {
        MaterialList_Clear(common);
        free(common);
    }
}

/* 1DBDB0: Mat_Reload_f */
void Mat_Reload_f(void)
{
    gEngfuncs.Con_DPrintf("\nFlushing All Materials...\n");
    Materials_LoadMap();
    if (mat_autocreate->value == 1)
        gEngfuncs.Cvar_SetValue("mat_autocreate", 0);
}
