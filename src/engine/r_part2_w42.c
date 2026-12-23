/* r_part2_w42.c - particles: the network message (callers of FORCE-listed functions), agent w42 */
#include "r_w42.h"

/* MSG_ReadShort / MSG_ReadChar / MSG_ReadByte as R_ParseParticleEffect inlines them */
static int w42_readshort(void)
{
    int c;
    if (msg_readcount + 2 > net_message_cursize) {
        msg_badread = 1;
        return -1;
    }
    c = (short)(net_message_data[msg_readcount] + (net_message_data[msg_readcount + 1] << 8));
    msg_readcount += 2;
    return c;
}
static int w42_readchar(int sign)
{
    int c;
    if (msg_readcount + 1 > net_message_cursize) {
        msg_badread = 1;
        return -1;
    }
    c = sign ? (signed char)net_message_data[msg_readcount] : net_message_data[msg_readcount];
    msg_readcount++;
    return c;
}

/* 083750: R_ParseParticleEffect: svc_particle (origin, direction / 16, count (255 = 1024), colour) */
void R_ParseParticleEffect(void)
{
    vec3_t org, dir;
    int i, count, color;

    for (i = 0; i < 3; i++)
        org[i] = w42_readshort() * 0.125;
    for (i = 0; i < 3; i++)
        dir[i] = w42_readchar(1) * 0.0625;
    count = w42_readchar(0);
    color = w42_readchar(0);
    if (count == 255)
        count = 1024;
    R_RunParticleEffect(org, dir, color, count);
}

