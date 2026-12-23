/* net_lag_w29.c - net_ws.c's NET_ClearLagData (agent w29).  A file of its own: the engine headers declare it with
 * w5's test label (W5O), which a definition must not carry. */
#include "mathlib.h"

typedef struct w29l_packetlag_s {
    unsigned char *pPacketData;             /* +00 */
    int nSize;                              /* +04 */
    unsigned char net_from_[0x14];          /* +08 */
    float receivedTime;                     /* +1C */
    struct w29l_packetlag_s *pNext;         /* +20 */
    struct w29l_packetlag_s *pPrev;         /* +24 */
} w29l_packetlag_t;
void free(void *p);                         /* 22C609 */
#ifdef DECOMP_TEST
void w29o_free(void *p);
#define free w29o_free
#endif

/* 06BC20: NET_ClearLagData (ebx = list) - frees every packet held back by the fake lag */
void NET_ClearLagData(void *list_)
{
    w29l_packetlag_t *list = list_, *p, *n;
    p = list->pNext;
    if (p) {
        while (p != list) {
            n = p->pNext;
            p->pPrev->pNext = p->pNext;
            p->pNext->pPrev = p->pPrev;
            p->pPrev = 0;
            p->pNext = 0;
            if (p->pPacketData) {
                free(p->pPacketData);
                p->pPacketData = 0;
            }
            free(p);
            p = n;
            if (!n)
                break;
        }
    }
    list->pPrev = list;
    list->pNext = list;
}
