/* cl_tent_w27.c - temporary entity messages (cl_tent.c), agent w27 */
#include "cl_w27.h"

/* 038310: CL_ParseTextMessage - TE_TEXTMESSAGE: a HUD text on one of 4 channels, shown through the client's
 * "HudText" message */
void CL_ParseTextMessage(void)
{
    int channel = MSG_ReadByteInline() % 4;
    client_textmessage_t *m = &tent_textmessage[channel];
    const char *name;
    char *text;

    m->x = (float)((xreal)MSG_ReadShortInline() * (1.0 / 8192));
    m->y = (float)((xreal)MSG_ReadShortInline() * (1.0 / 8192));
    m->effect = MSG_ReadByteInline();
    m->r1 = MSG_ReadByteInline();
    m->g1 = MSG_ReadByteInline();
    m->b1 = MSG_ReadByteInline();
    m->a1 = MSG_ReadByteInline();
    m->r2 = MSG_ReadByteInline();
    m->g2 = MSG_ReadByteInline();
    m->b2 = MSG_ReadByteInline();
    m->a2 = MSG_ReadByteInline();
    m->fadein = (float)((xreal)MSG_ReadWordInline() * (1.0 / 256));
    m->fadeout = (float)((xreal)MSG_ReadWordInline() * (1.0 / 256));
    m->holdtime = (float)((xreal)MSG_ReadWordInline() * (1.0 / 256));
    if (m->effect == 2)
        m->fxtime = (float)((xreal)MSG_ReadWord() * (1.0 / 256));
    name = tent_textmessageNames[channel];
    text = tent_textmessageText[channel];
    m->pName = name;
    m->pMessage = text;
    Q_strncpyInline(text, MSG_ReadString(), 511);
    tent_textmessageText[channel][511] = 0;
    DispatchDirectUserMsg("HudText", Q_strlenInline(name), (void *)name);
}
