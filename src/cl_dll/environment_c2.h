#ifndef ENVIRONMENT_C2_H
#define ENVIRONMENT_C2_H
/* environment_c2.h: weather and wind of the client */
#include "particleman_c2.h"
enum { WEATHER_NONE, WEATHER_RAIN, WEATHER_SNOW };
typedef struct {
    int m_WeatherType;
    bool_t m_bHasGrass;                      /* 04: the map has textures of the material grass: blades of grass around the player */
    bool_t m_bFirstGrass;                    /* 05 */
    vec3_t m_vecWeatherOrigin;               /* 08: the view */
    float m_flWeatherTime;                   /* 14: next drops */
    vec3_t m_vecGrassOrigin;                 /* 18 */
    float m_flGrassTime;                     /* 24 */
    vec3_t m_vecForward;                     /* 28 */
    void *m_pSnowSprite, *m_pRainSprite, *m_pRipple, *m_pRainSplash;   /* 34 */
    void *m_pGrassSprite1, *m_pGrassSprite2; /* 44: never loaded here */
    vec3_t m_vecWind;                        /* 4C */
    float m_flWindTime;                      /* 58: next change of the wind */
    vec3_t m_vecDesiredWind;                 /* 5C */
    float m_flDesiredWindSpeed, m_flIdealYaw;   /* 68 */
    float m_flOldTime;                       /* 70 */
    float m_flWindMinX, m_flWindMaxX, m_flWindMinY, m_flWindMaxY;   /* 74 */
    float m_flMinWindWait, m_flMaxWindWait;  /* 84 */
    byte _x8C[0x100];
    float m_flGrassRadius;                   /* 18C */
    float m_flGrassMinSize, m_flGrassMaxSize;   /* 190 */
    int m_iGrassCount, m_iGrassAlive;        /* 198 */
} CClientEnvironment;
_Static_assert(__builtin_offsetof(CClientEnvironment, m_vecWind) == 0x4C && __builtin_offsetof(CClientEnvironment, m_flGrassRadius) == 0x18C && __builtin_offsetof(CClientEnvironment, m_iGrassAlive) == 0x19C, "CClientEnvironment");
GLOBAL(CClientEnvironment, g_Environment);   /* 57EEF0 */
void CEnvironment_Reset(CClientEnvironment *self);
#endif
