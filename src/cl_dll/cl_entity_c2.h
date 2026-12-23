#ifndef CL_ENTITY_C2_H
#define CL_ENTITY_C2_H
/* cl_entity_c2.h - the client's entities: only the fields used so far */
typedef struct { byte mouthopen, sndcount; int sndavg; } mouth_t;
typedef struct cl_entity_s {
    char m_x0[0x680];
    mouth_t mouth;
    char m_x688[0x74C - 0x688];
} cl_entity_t;
_Static_assert(sizeof(cl_entity_t) == 0x74C, "cl_entity_t");
GLOBAL(cl_entity_t *, cl_entities);          /* 551890 */
GLOBAL(int, cl_max_edicts);                  /* 749D40 */
#endif
