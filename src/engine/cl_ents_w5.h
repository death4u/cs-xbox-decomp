/* cl_ents_w5.h - the Xbox client entity layout (packed; offsets from the binary and its delta field table at 372480) */
#ifndef CL_ENTS_W5_H
#define CL_ENTS_W5_H
#include "cl_demo_w5.h"
/* entity_state_t, 0xFB bytes, packed (fields named by the delta table; the rest from the code) */
#define ES_MOVETYPE 0x08                  /* byte */
#define ES_NUMBER 0x0A                    /* short */
#define ES_MODELINDEX 0x0C                /* int */
#define ES_MSG_TIME 0x18                  /* float */
#define ES_ANIMTIME 0x30                  /* float */
#define ES_ORIGIN 0x44                    /* vec3 */
#define ES_ANGLES 0x50                    /* vec3 */
#define ES_SIZE 0xFB
/* cl_entity_t */
#define ENT_INDEX 0x000                   /* int */
#define ENT_PLAYER 0x004                  /* int */
#define ENT_BASELINE 0x008
#define ENT_PREVSTATE 0x103
#define ENT_CURSTATE 0x1FE
#define ENT_CURRENT_POSITION 0x2FC        /* int: index into ph */
#define ENT_PH 0x300                      /* position_history_t ph[32]: animtime, origin, angles (0x1C each) */
#define ENT_ORIGIN 0x6C0
#define ENT_ANGLES 0x6CC
#define ENT_ATTACHMENT 0x6D8              /* vec3 attachment[4] */
#define ENT_MODEL 0x70C                   /* model_t * */
/* packed data (Xbox layouts, odd offsets): a one-member packed struct makes gcc use unaligned-safe loads / stores
 * (an aligned(1) attribute inside a cast is ignored) */
#define EF(ent, off, type) (((struct __attribute__((packed)) { type v; } *)((unsigned char *)(ent) + (off)))->v)
#define EV(ent, off) ((ufloat *)((unsigned char *)(ent) + (off)))
#endif
