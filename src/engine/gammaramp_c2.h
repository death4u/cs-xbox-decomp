#ifndef GAMMARAMP_C2_H
#define GAMMARAMP_C2_H
/* gammaramp_c2.h - the look-up tables between the frame buffer and the television (the device keeps two, one for each buffer) */
int memcmp(const void *a, const void *b, unsigned n);
typedef struct { byte red[256], green[256], blue[256]; } D3DGAMMARAMP;
#define DEVICE_GAMMARAMPS (&DEVICE_AT(0x1E04, D3DGAMMARAMP))
#define DEVICE_GAMMARAMP_DIRTY (&DEVICE_AT(0x2404, int))
#define DEVICE_GAMMARAMP_CURRENT DEVICE_AT(0x240C, int)
#define DEVICE_SWAPCOUNT DEVICE_AT(0x2478, unsigned)
static inline void setIdentityRamp(D3DGAMMARAMP *ramp)
{
    unsigned i;
    for (i = 0; i < 256; i++) ramp->red[i] = ramp->green[i] = ramp->blue[i] = i;
}
/* D3DDevice_GetGammaRamp, D3DDevice_SetGammaRamp: only when it changes */
static inline void setGammaRamp(const D3DGAMMARAMP *ramp)
{
    unsigned next = DEVICE_SWAPCOUNT & 1;
    if (!memcmp(&DEVICE_GAMMARAMPS[DEVICE_GAMMARAMP_CURRENT], ramp, sizeof(*ramp))) return;
    DEVICE_GAMMARAMPS[next] = *ramp;
    DEVICE_GAMMARAMP_CURRENT = next;
    DEVICE_GAMMARAMP_DIRTY[next] = TRUE;
}
#endif
