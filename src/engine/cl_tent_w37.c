/* cl_tent_w37.c - client temp entity effects (cl_tent.c 0x034920..0x03B260), agent w37 (continues cl_tent_w35.c) */
#include <stddef.h>
#include "cl_w37.h"

#define I32(p, o) EF(p, o, int)
#define F32(p, o) EF(p, o, float)

/* 034920: R_FizzEffect - bubbles rising inside ent's model box, drifting along its yaw at the speed coded in its
 * rendercolor (r * 256 + g, negative when b) */
void R_FizzEffect(byte *ent, int modelIndex, int density)
{
    model_t *mod;
    byte *m, *t;
    int w, h, frames, i, z;
    float height, sx, sy, org[3];
    xreal speed, a;

    if (!EF(ent, ENT_MODEL_W35, byte *) || !modelIndex)
        return;
    mod = CL_GetModelByIndex(modelIndex);
    if (!mod)
        return;
    m = EF(ent, ENT_MODEL_W35, byte *);
    height = F32(m, MOD_MAXS_W35 + 8) - F32(m, MOD_MINS_W35 + 8);
    w = Q_ftol(F32(m, MOD_MAXS_W35) - F32(m, MOD_MINS_W35));
    h = Q_ftol(F32(m, MOD_MAXS_W35 + 4) - F32(m, MOD_MINS_W35 + 4));
    speed = EF(ent, 0x25A, byte) * (xreal)256.0 + EF(ent, 0x25B, byte);   /* curstate.rendercolor */
    if (EF(ent, 0x25C, byte))
        speed = -speed;
    a = F32(ent, ENT_ANGLES_W35 + 4) * (xreal)(M_PI / 180.0);
    sx = (float)(R_cos_w33(a) * speed);
    sy = (float)(R_sin_w33(a) * speed);
    frames = ModelFrameCount(mod);
    for (i = 0; i < density + 1; i++) {
        org[0] = RandomLong(0, w - 1) + F32(EF(ent, ENT_MODEL_W35, byte *), MOD_MINS_W35);
        m = EF(ent, ENT_MODEL_W35, byte *);
        org[1] = RandomLong(0, h - 1) + F32(m, MOD_MINS_W35 + 4);
        org[2] = F32(m, MOD_MINS_W35 + 8);
        t = efx_CL_TempEntAlloc(org, mod);
        if (!t)
            return;
        I32(t, TE_FLAGS) |= FTENT_SINEWAVE;
        F32(t, TE_X) = org[0];
        F32(t, TE_Y) = org[1];
        F32(t, TE_VEL) = sx;
        F32(t, TE_VEL + 4) = sy;
        z = RandomLong(80, 140);
        F32(t, TE_VEL + 8) = (float)z;
        F32(t, TE_DIE) = (float)(height / (xreal)z + cl_time - 0.1);
        F32(t, TE_FRAME) = (float)RandomLong(0, frames - 1);
        I32(t, TE_RENDERMODE) = kRenderTransAlpha_W37;
        EF(t, TE_RENDERAMT, byte) = 255;
        F32(t, TE_SCALE) = (float)(1.0 / RandomFloat(2.0f, 5.0f));
    }
}
