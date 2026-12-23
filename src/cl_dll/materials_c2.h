#ifndef MATERIALS_C2_H
#define MATERIALS_C2_H
/* materials_c2.h: what bullets do to the textures of a map: materials/<map>.mat gives every texture a material (debris
 * sprites, smoke, sparks, decals); materials/defaults/<type>.mat holds the values of each kind of material */
#include "cl_dll_c2.h"
typedef struct {
    char type;                               /* 'C' concrete, 'M' metal ... as in PM_FindTextureType, 'A' grass */
    char sprite[0x27];                       /* 01: "sprites/<name>.spr" */
    int spriteNum;                           /* 28: number of variants */
    float size, scaleSpeed, brightness, fadeSpeed, life;   /* 2C */
    float originalGravity, afterDampGravity; /* 40 */
    float dampVelMod;                        /* 48 */
    int _x4C[4];
    float velMod;                            /* 5C */
    int renderMode;                          /* 60 */
    vec3_t color;                            /* 64 */
    float dampingTime;                       /* 70 */
    int flags, afterDampFlags;               /* 74: collision flags of the particles */
    int allowDebris, allowSmoke, allowSparks, allowImpacts;   /* 7C */
    vec3_t smokeColor;                       /* 8C */
    char decalName[0x20];                    /* 98 */
    float minScale, maxScale;                /* B8 */
    int decalNum, randomFlip;                /* C0 */
    int index;                               /* C8 */
    char name[0x20];                         /* CC: the texture */
} material_info_t;
_Static_assert(sizeof(material_info_t) == 0xEC && __builtin_offsetof(material_info_t, renderMode) == 0x60 && __builtin_offsetof(material_info_t, name) == 0xCC, "material_info_t");
typedef struct material_s { int index; char name[0x40]; struct material_s *next; material_info_t *info; } material_t;
_Static_assert(sizeof(material_t) == 0x4C, "material_t");
typedef struct { int count; int created; material_t *head, *tail; } material_list_t;
#define MAX_MATERIALS 0x200
GLOBAL(material_list_t, g_Materials);        /* 57F090 */
GLOBAL(material_list_t *, g_pMaterialList);  /* 380DA4: the list being filled, g_Materials most of the time */
int Material_FromTrace(const pmtrace_t *tr, float *start, float *end);
static inline material_info_t *Material_GetInfo(int index)
{
    material_t *material;

    for (material = g_Materials.head; material; material = material->next)
        if (material->index == index)
            return material->info;
    return NULL;
}
/* the name of a map texture without the animation prefix (-0, +a) and the flag character ({ ! ~ or a space) */
static inline const char *BaseTextureName(const char *name)
{
    if (*name == '-' || *name == '+')
        name += 2;
    if (*name == '{' || *name == '!' || *name == '~' || *name == ' ')
        name++;
    return name;
}
#endif
