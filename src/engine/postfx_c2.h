#ifndef POSTFX_C2_H
#define POSTFX_C2_H
/* postfx_c2.h - what happens to the finished picture: "bloom" (cvar cl_hdrbloom) and the automatic brightness (cl_dynamicgamma) */
#include "../cl_dll/world_mesh_c2.h"
typedef struct { DWORD Common, Data, Lock, Format, Size; void *Parent; } D3DTexture;    /* Parent: of a surface only */
typedef struct { DWORD Format, Type, Usage, Size, MultiSampleType, Width, Height; } D3DLevelDesc;
typedef struct { int value[4]; } StageValues;       /* of a texture stage state, for the four stages */
typedef struct { int allocator; StageValues *begin, *end, *capacity; } StageValuesVector;
typedef struct {
    byte rendering;                             /* between PostEffect_Begin and PostEffect_End */
    byte saved;                                 /* the states below are valid */
    D3DTexture *small, *blurredY, *blurredXY;   /* the picture in 1 / 2^cl_hdrblur of the size, and blurred */
    D3DTexture *result;                         /* the one to be added to the picture */
    byte gamma[0x448 - 0x14];                   /* automatic brightness: 0BDFC0, 0BEE10 */
    int blurShader, shrinkShader;               /* pixel shader handles */
    IntVector stageStates;                      /* 450: the states of the texture stages that are saved ... */
    IntVector renderStates;                   /* ... and the render states */
    IntVector renderValues;
} PostEffect;
_Static_assert(__builtin_offsetof(PostEffect, blurShader) == 0x448 && sizeof(PostEffect) == 0x480, "PostEffect");
GLOBAL(PostEffect, g_PostEffect);               /* 5539F8 */
GLOBAL(StageValuesVector, g_SavedStageValues);  /* 5539E8 */
GLOBAL(void *, g_SavedTextures[4]);             /* 55208C */
GLOBAL(cvar_t, cl_hdrbloom); GLOBAL(cvar_t, cl_hdrblur); GLOBAL(cvar_t, cl_dynamicgamma);   /* 37A588, 37A59C, 37A2F0 */
int PostEffect_SaveStates(PostEffect *self);
int PostEffect_RestoreStates(PostEffect *self);
int PostEffect_AddToPicture(PostEffect *self, int blend);
int PostEffect_Blur(PostEffect *self, D3DTexture *target, D3DTexture *source, unsigned count, const vec3_t *samples, unsigned shrinkX, unsigned shrinkY,
    const int *to, const int *from);
int PostEffect_Shrink(PostEffect *self, D3DTexture *target, D3DTexture *source, unsigned shrinkX, unsigned shrinkY, const int *to, const int *from);
int PostEffect_MakeBloom(PostEffect *self);
void PostEffect_Draw(void); void PostEffect_Begin(void); void PostEffect_End(void);
void StageValuesVector_Resize(StageValuesVector *self, int count, StageValues value);
#endif
