/* xbox_sound_c2.c - the sounds of the engine over the AudioEngine; small helpers of the engine */
#include "sound_c2.h"
void *GetDispatch(const char *name);
void *Hunk_Alloc(int size);
void *GetEntityDispatch(const char *name);
int sprintf(char *out, const char *format, ...);

/* 0BEE90: Xbox_PlayMapAmbience */
void Xbox_PlayMapAmbience(const char *map)
{
    char name[256];
    sprintf(name, "4ch_amb_%s.wav", map);
    S_Play2D(name, TRUE);
}

/* 0BEEE0: S_StartChannel - there is never a cached sound to give back */
sfxcache_t *S_StartChannel(const channel_t *channel, const char *name)
{
    S_Play3D(name, channel->origin, channel->master_vol);
    return NULL;
}

/* 0BEF00: GetEntityDispatch - the entity functions of the engine's table look for their address in the game DLL */
void *GetEntityDispatch(const char *name)
{
    return GetDispatch(name);
}

/* 0B34E0: GLPoly_Alloc (gl_rsurf.c) */
typedef struct glpoly_s { struct glpoly_s *next, *chain; int numverts, flags; float (*verts)[7]; } glpoly_t;
glpoly_t *GLPoly_Alloc(int numverts)
{
    glpoly_t *poly = Hunk_Alloc(sizeof(glpoly_t));
    if (!poly) return NULL;
    poly->verts = Hunk_Alloc(numverts * sizeof(poly->verts[0]));
    return poly;
}
