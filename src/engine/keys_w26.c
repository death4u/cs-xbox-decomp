/* keys_w26.c - keys.c leftovers (agent w26): chat message input, key name lookups; the engine's interface registry */
#include "w26.h"

/* 065B10: CreateInterface (the engine's interface registry) */
void *CreateInterface(const char *pName, int *pReturnCode)
{
    w26_InterfaceReg *pCur;
    for (pCur = s_pInterfaceRegs; pCur; pCur = pCur->m_pNext) {
        if (!strcmp(pCur->m_pName, pName)) {
            if (pReturnCode)
                *pReturnCode = 0;
            return pCur->m_CreateFn();
        }
    }
    if (pReturnCode)
        *pReturnCode = 1;
    return 0;
}

/* 065B90: Key_Message (eax = key: typing a say / say_team message) */
void Key_Message(int key)
{
    if (key == 13 || key == 169) {   /* K_ENTER, K_KP_ENTER */
        Cbuf_AddText(message_type);
        Cbuf_AddText(" \"");
        Cbuf_AddText(chat_buffer);
        Cbuf_AddText("\"\n");
        key_dest = 0;   /* key_game */
        chat_bufferlen = 0;
        chat_buffer[0] = 0;
        strcpy(message_type, "say");
        return;
    }
    if (key == 27) {   /* K_ESCAPE */
        key_dest = 0;
        chat_bufferlen = 0;
        chat_buffer[0] = 0;
        return;
    }
    if (key < 32 || key > 127)
        return;
    if (key == 127) {   /* K_BACKSPACE */
        if (chat_bufferlen) {
            chat_bufferlen--;
            chat_buffer[chat_bufferlen] = 0;
        }
        return;
    }
    if (chat_bufferlen == 120)
        return;
    chat_buffer[chat_bufferlen++] = (char)key;
    chat_buffer[chat_bufferlen] = 0;
}

/* 065C70: Key_StringToKeynum (edi = str: a single character is its own key number, -1 when unknown) */
int Key_StringToKeynum(const char *str)
{
    w26_keyname_t *kn;
    if (!str || !str[0])
        return -1;
    if (!str[1])
        return str[0];
    for (kn = keynames; kn->name; kn++) {
        if (!Q_strncasecmp(kn->name, str, 99999))
            return kn->keynum;
    }
    return -1;
}

/* 065CD0: Key_KeynumToString (ecx = keynum) */
const char *Key_KeynumToString(int keynum)
{
    w26_keyname_t *kn;
    if (keynum == -1)
        return "<KEY NOT FOUND>";
    if (keynum > 32 && keynum < 127) {
        key_tinystr[0] = (char)keynum;
        key_tinystr[1] = 0;
        return key_tinystr;
    }
    for (kn = keynames; kn->name; kn++) {
        if (keynum == kn->keynum)
            return kn->name;
    }
    return "<UNKNOWN KEYNUM>";
}
