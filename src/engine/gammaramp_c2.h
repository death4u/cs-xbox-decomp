#ifndef GAMMARAMP_C2_H
#define GAMMARAMP_C2_H
/* gammaramp_c2.h - the look-up tables between the frame buffer and the television (the device keeps two, one for each buffer) */
int memcmp(const void *a, const void *b, unsigned n);
typedef struct { byte red[256], green[256], blue[256]; } D3DGAMMARAMP;
#include "inline_d3d.h"
static inline void setIdentityRamp(D3DGAMMARAMP *ramp)
{
    unsigned i;
    for (i = 0; i < 256; i++) ramp->red[i] = ramp->green[i] = ramp->blue[i] = i;
}
/* D3DDevice_GetGammaRamp, D3DDevice_SetGammaRamp: only when it changes */
static inline void setGammaRamp(const D3DGAMMARAMP *ramp) { D3DDevice_SetGammaRamp_X(ramp); }
#endif
