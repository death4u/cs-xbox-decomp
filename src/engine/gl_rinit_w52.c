/* gl_rinit_w52.c - R_Init (gl_rmisc.c; agent w52) */
#include "r_w52.h"

void Cmd_AddCommand(const char *name, void (*function)(void));   /* 03C760 */
void Cvar_RegisterVariable(cvar_t *var);    /* 0422A0 */
void Cvar_SetValue(const char *name, float value);   /* 0421F0 */
void R_Envmap_f(void);                      /* 04F330 (not decompiled: not in the function list) */
void R_ReadPointFile_f(void);               /* 083220 (not decompiled: not in the function list) */
void GL_Dump_f(void);                       /* 04F060 (not decompiled: not in the function list) */
void R_InitParticles(void);                 /* 082EB0 (r_part_w42.c) */
void R_InitParticleTexture(void);           /* 04F250 */
void R_InitEmptyTexture(void);              /* 04F1C0 */
void R_TimeRefresh_f(void);                 /* 04FA70 */
GLOBAL(cvar_t, jcab_render);                /* 3771CC */
GLOBAL(cvar_t, jcab_render_bsp);            /* 3771E0 */
GLOBAL(cvar_t, jcab_render_brush);          /* 3771F4 */
GLOBAL(cvar_t, particle_coverage);          /* 377208 */
GLOBAL(cvar_t, edgeAA);                     /* 37721C */
GLOBAL(cvar_t, edgeAAShow);                 /* 377230 */
GLOBAL(cvar_t, ati_subdiv);                 /* 377244 */
GLOBAL(cvar_t, ati_npatch);                 /* 377258 */
GLOBAL(cvar_t, r_cachestudio);              /* 378AC8 */
GLOBAL(cvar_t, r_cullsequencebox);          /* 378ADC */
GLOBAL(cvar_t, r_bmodelinterp);             /* 37726C */
GLOBAL(cvar_t, r_bmodelhighfrac);           /* 377280 */
GLOBAL(cvar_t, r_norefresh);                /* 377294 */
GLOBAL(cvar_t, r_decals);                   /* 3772F8 */
GLOBAL(cvar_t, mp_decals);                  /* 37730C */
GLOBAL(cvar_t, r_anamorphic);               /* 3773E8 */
GLOBAL(cvar_t, r_drawviewmodel);            /* 3772BC */
GLOBAL(cvar_t, r_wateralpha);               /* 377348 */
GLOBAL(cvar_t, r_speeds);                   /* 3772D0 */
GLOBAL(cvar_t, d_spriteskip);               /* 3773D4 */
GLOBAL(cvar_t, r_wadtextures);              /* 3773AC */
GLOBAL(cvar_t, r_mmx);                      /* 377384 */
GLOBAL(cvar_t, r_traceglow);                /* 377398 */
GLOBAL(cvar_t, r_glowshellfreq);            /* 3773C0 */
GLOBAL(cvar_t, r_vertexbuffers);            /* 3773FC */
GLOBAL(cvar_t, r_detailtextures);           /* 377410 */
GLOBAL(cvar_t, gl_cull);                    /* 377438 */
GLOBAL(cvar_t, gl_affinemodels);            /* 37744C */
GLOBAL(cvar_t, gl_playermip);               /* 377474 */
GLOBAL(cvar_t, gl_nocolors);                /* 377488 */
GLOBAL(cvar_t, gl_dither);                  /* 3774D8 */
GLOBAL(cvar_t, gl_spriteblend);             /* 3774EC */
GLOBAL(cvar_t, gl_polyoffset);              /* 377500 */
GLOBAL(cvar_t, gl_lightholes);              /* 377514 */
GLOBAL(cvar_t, gl_keeptjunctions);          /* 37749C */
GLOBAL(cvar_t, gl_reporttjunctions);        /* 3774B0 */
GLOBAL(cvar_t, gl_wateramp);                /* 3774C4 */
GLOBAL(cvar_t, gl_overbright);              /* 377578 */
GLOBAL(cvar_t, gl_zmax);                    /* 377528 */
GLOBAL(cvar_t, gl_flipmatrix);              /* 3775A0 */
GLOBAL(int, gl_mtexable);                   /* 37778C */
GLOBAL(int, gl_texsort);                    /* 3775DC (gl_texsort.value's place? an int flag here) */
GLOBAL(int, playertextures);                /* 6E8780: 16 texture numbers for player skins */

/* 04F640: R_Init: the renderer's commands and cvars, r_decals 300, no texture sorting with multitexture, the particles,
 * the particle and empty textures, 16 player skin texture numbers */
void R_Init(void)
{
    Cmd_AddCommand("timerefresh", R_TimeRefresh_f);
    Cmd_AddCommand("envmap", R_Envmap_f);
    Cmd_AddCommand("pointfile", R_ReadPointFile_f);
    Cmd_AddCommand("gl_dump", GL_Dump_f);
    Cvar_RegisterVariable(&jcab_render);
    Cvar_RegisterVariable(&jcab_render_bsp);
    Cvar_RegisterVariable(&jcab_render_brush);
    Cvar_RegisterVariable(&particle_coverage);
    Cvar_RegisterVariable(&edgeAA);
    Cvar_RegisterVariable(&edgeAAShow);
    Cvar_RegisterVariable(&ati_subdiv);
    Cvar_RegisterVariable(&ati_npatch);
    Cvar_RegisterVariable(&gl_wireframe);
    Cvar_RegisterVariable(&r_cachestudio);
    Cvar_RegisterVariable(&r_cullsequencebox);
    Cvar_RegisterVariable(&r_bmodelinterp);
    Cvar_RegisterVariable(&r_bmodelhighfrac);
    Cvar_RegisterVariable(&r_norefresh);
    Cvar_RegisterVariable(&r_lightmap);
    Cvar_RegisterVariable(&r_fullbright);
    Cvar_RegisterVariable(&r_decals);
    Cvar_RegisterVariable(&mp_decals);
    Cvar_SetValue("r_decals", 300.0f);
    Cvar_RegisterVariable(&r_anamorphic);
    Cvar_RegisterVariable(&r_drawentities);
    Cvar_RegisterVariable(&r_drawviewmodel);
    Cvar_RegisterVariable(&r_mirroralpha);
    Cvar_RegisterVariable(&r_wateralpha);
    Cvar_RegisterVariable(&r_dynamic);
    Cvar_RegisterVariable(&r_novis);
    Cvar_RegisterVariable(&r_speeds);
    Cvar_RegisterVariable(&d_spriteskip);
    Cvar_RegisterVariable(&r_wadtextures);
    Cvar_RegisterVariable(&r_mmx);
    Cvar_RegisterVariable(&r_traceglow);
    Cvar_RegisterVariable(&r_glowshellfreq);
    Cvar_RegisterVariable(&r_vertexbuffers);
    Cvar_RegisterVariable(&r_detailtextures);
    Cvar_RegisterVariable(&gl_clear);
    Cvar_RegisterVariable(&gl_cull);
    Cvar_RegisterVariable(&gl_affinemodels);
    Cvar_RegisterVariable(&gl_playermip);
    Cvar_RegisterVariable(&gl_nocolors);
    Cvar_RegisterVariable(&gl_dither);
    Cvar_RegisterVariable(&gl_spriteblend);
    Cvar_RegisterVariable(&gl_polyoffset);
    Cvar_RegisterVariable(&gl_lightholes);
    Cvar_RegisterVariable(&gl_keeptjunctions);
    Cvar_RegisterVariable(&gl_reporttjunctions);
    Cvar_RegisterVariable(&gl_wateramp);
    Cvar_RegisterVariable(&gl_overbright);
    Cvar_RegisterVariable(&gl_zmax);
    Cvar_RegisterVariable(&gl_alphamin);
    Cvar_RegisterVariable(&gl_flipmatrix);
    Cvar_RegisterVariable(&gl_monolights);
    if (gl_mtexable) {
        gl_texsort = 0;
        Cvar_SetValue("gl_overbright", 0);
    }
    R_InitParticles();
    R_InitParticleTexture();
    R_InitEmptyTexture();
    playertextures = xpr_numtextures;
    xpr_numtextures += 16;
}

void Q_memset(void *dest, int fill, int count);   /* 03DA50 (edx = dest, eax = fill, ecx = count) */
int Q_strncmp(const char *s1, const char *s2, int count);   /* 03DC00 (eax, edx, ecx) */
void R_ClearParticles(void);                /* 0830F0 */
void R_DecalInit(void);                     /* 053020 */
void V_InitLevel(void);                     /* 0B6770 */
void GL_BuildLightmaps(void);               /* 0529C0 */
void R_LoadSkys(void);                      /* 057E50 */
void GL_UnloadTextures(void);               /* 0486F0 */
GLOBAL(int, d_lightstylevalue[256]);        /* 6E7BA0 */
GLOBAL(cl_entity_t, r_worldentity);         /* 6E8020 */
GLOBAL(int, r_skytexturenum);               /* 6E77E4 */
GLOBAL(int, mirrortexturenum);              /* 6E877C */
GLOBAL(cvar_t, gl_wateramp);                /* 3774C4 */

/* 04F8D0: R_NewMap: normal light styles, the world entity, no efrags, the particles, decals, view, lightmaps; the sky
 * and mirror (window02_1) textures found; the sky loaded; the world's wave height (gl_wateramp) in its scale; the
 * previous map's textures unloaded */
void R_NewMap(void)
{
    int i;

    for (i = 0; i < 256; i++)
        d_lightstylevalue[i] = 264;             /* normal light value */
    Q_memset(&r_worldentity, 0, sizeof(r_worldentity));
    r_worldentity.model = cl_worldmodel;
    for (i = 0; i < cl_worldmodel->numleafs; i++)   /* clear out efrags in case the level hasn't been reloaded */
        cl_worldmodel->leafs[i].efrags = 0;
    r_viewleaf = 0;
    R_ClearParticles();
    R_DecalInit();
    V_InitLevel();
    GL_BuildLightmaps();
    r_skytexturenum = -1;
    mirrortexturenum = -1;
    for (i = 0; i < cl_worldmodel->numtextures; i++) {
        if (!cl_worldmodel->textures[i])
            continue;
        if (!Q_strncmp("sky", cl_worldmodel->textures[i]->name, 3))
            r_skytexturenum = i;
        if (!Q_strncmp("window02_1", cl_worldmodel->textures[i]->name, 10))
            mirrortexturenum = i;
        cl_worldmodel->textures[i]->texturechain = 0;
    }
    R_LoadSkys();
    cl_entities[0].curstate.scale = gl_wateramp.value;
    GL_UnloadTextures();
}
