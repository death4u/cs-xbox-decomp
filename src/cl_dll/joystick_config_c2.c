/* joystick_config_c2.c - Xbox: which stick moves and which one looks, and the .cfg files of the button layouts */
#include "joystick_config_c2.h"
#define CUSTOM_CFG "_custom.cfg"
#define STICK_LEFT 0x40
#define STICK_RIGHT 0x80
GLOBAL(JoystickConfig *, g_pJoystickConfig); /* 552C9C */
GLOBAL(void *, JoystickConfig_vtbl[]);       /* 361C8C */
typedef struct { byte _pad[0x238]; int m_nFileSize; } CLangArchive;      /* the localised archive (fs_base_c2.c): only what is used here */
GLOBAL(CLangArchive **, g_pLangFile);        /* 552744 */
GLOBAL(unsigned, cmd_argc); GLOBAL(const char *, cmd_argv[80]); GLOBAL(const char *, cmd_null_string);
GLOBAL(void, (*g_pfnCmdArgcHook)(void)); GLOBAL(void, (*g_pfnCmdArgvHook)(int *index));
static inline int Cmd_Argc(void) { g_pfnCmdArgcHook(); return cmd_argc; }
static inline const char *Cmd_Argv(int index) { g_pfnCmdArgvHook(&index); return (unsigned)index < cmd_argc ? cmd_argv[index] : cmd_null_string; }
msvc_string *MStr_ConstructCStr(msvc_string *s, const char *p);
void Cmd_AddCommand(const char *name, void (*function)(void));
void Cbuf_AddText(const char *text); void Cbuf_Execute(void);
byte CLangArchive_OpenFile(CLangArchive *self, const char *name); int CLangArchive_Read(CLangArchive *self, void *output, int size); void CLangFile_Close(CLangArchive **self);
void JoystickConfig_ExecLayout(const char *name);
static inline void MStr_Free(msvc_string *s)
{
    if (s->res >= 16 && s->bx.ptr) free(s->bx.ptr);
    MSTR_INIT(s);
}

/* 1B6620: LoadConfig_f - command loadconfig <layout> */
void LoadConfig_f(void)
{
    if (Cmd_Argc() == 2)
        JoystickConfig_ExecLayout(Cmd_Argv(1));
}

/* 1B6670: JoystickConfig_Init */
void JoystickConfig_Init(void)
{
    JoystickConfig *config;
    if (g_pJoystickConfig) {
        V_JoystickConfig_ScalarDeletingDtor(g_pJoystickConfig, 1);
        g_pJoystickConfig = NULL;
    }
    config = malloc(sizeof(JoystickConfig));
    if (config) {
        config->vtbl = JoystickConfig_vtbl;
        config->m_pList = NULL;
    }
    g_pJoystickConfig = config;
    Cmd_AddCommand("loadconfig", LoadConfig_f);
}

/* 1B6710: JoystickConfig_ReadCustomLayout - the text of a changed layout, from the saved file */
void JoystickConfig_ReadCustomLayout(const char *filename)
{
    msvc_string text, name;
    char *data;
    int size;
    if (!g_pLangFile || !CLangArchive_OpenFile(*g_pLangFile, filename))
        return;
    size = (*g_pLangFile)->m_nFileSize;
    data = malloc(size);
    CLangArchive_Read(*g_pLangFile, data, size);
    MSTR_INIT(&text);
    MStr_ConstructRange(data, &text, data + size);
    MStr_ConstructCStr(&name, filename);
    MStr_AssignSub(StringMap_Index(&g_CustomConfigs, &name), &text, 0, MSTR_NPOS);
    MStr_Free(&name);
    if (data) free(data);
    CLangFile_Close(g_pLangFile);
    MStr_Free(&text);
}

/* 1B6850: JoystickConfig_Load - of the profile of the player */
void JoystickConfig_Load(int stickLayout, int buttonLayout)
{
    byte leftButtons = buttonLayout;
    JoystickConfig_ReadCustomLayout("RStickRBut_custom.cfg");
    JoystickConfig_ReadCustomLayout("LStickRBut_custom.cfg");
    JoystickConfig_ReadCustomLayout("RStickLBut_custom.cfg");
    JoystickConfig_ReadCustomLayout("LStickLBut_custom.cfg");
    JoystickConfig_ReadCustomLayout("RMixStickRBut_custom.cfg");
    JoystickConfig_ReadCustomLayout("LMixStickRBut_custom.cfg");
    JoystickConfig_ReadCustomLayout("RMixStickLBut_custom.cfg");
    JoystickConfig_ReadCustomLayout("LMixStickLBut_custom.cfg");
    switch ((signed char)stickLayout) {
    case 0:
        g_pJoystickConfig->m_iMoveStick = STICK_LEFT;
        g_pJoystickConfig->m_iLookStick = STICK_RIGHT;
        JoystickConfig_ExecLayout(leftButtons ? "RStickLBut" : "RStickRBut");
        break;
    case 1:
        g_pJoystickConfig->m_iMoveStick = STICK_RIGHT;
        g_pJoystickConfig->m_iLookStick = STICK_LEFT;
        JoystickConfig_ExecLayout(leftButtons ? "LStickLBut" : "LStickRBut");
        break;
    case 2:
        g_pJoystickConfig->m_iMoveStick = STICK_RIGHT;
        g_pJoystickConfig->m_iLookStick = STICK_RIGHT;
        JoystickConfig_ExecLayout(leftButtons ? "RMixStickLBut" : "RMixStickRBut");
        break;
    case 3:
        g_pJoystickConfig->m_iMoveStick = STICK_LEFT;
        g_pJoystickConfig->m_iLookStick = STICK_LEFT;
        JoystickConfig_ExecLayout(leftButtons ? "LMixStickLBut" : "LMixStickRBut");
        break;
    default:
        JoystickConfig_ExecLayout("RStickRBut");
    }
}

/* 1B69B0: JoystickConfig_FreeList */
void JoystickConfig_FreeList(JoystickConfig *self)
{
    while (self->m_pList) {
        JoystickConfigItem *item = self->m_pList;
        self->m_pList = item->m_pNext;
        free(item);
    }
}

/* 1B6980: JoystickConfig_ScalarDeletingDtor */
void *JoystickConfig_ScalarDeletingDtor(JoystickConfig *self, int flags)
{
    self->vtbl = JoystickConfig_vtbl;
    JoystickConfig_FreeList(self);
    if (flags & 1) free(self);
    return self;
}

/* 1B69F0: JoystickConfig_ExecLayout - the changed layout if there is one, else the file */
void JoystickConfig_ExecLayout(const char *name)
{
    char text[264];
    msvc_string key;
    StringNode *it;
    sprintf(text, "%s%s", name, CUSTOM_CFG);
    MStr_ConstructCStr(&key, text);
    StringMap_Find(&g_CustomConfigs, &it, &key);
    MStr_Free(&key);
    if (it != g_CustomConfigs.head)
        Cbuf_AddText(MSTR(&it->pair.second));
    else {
        sprintf(text, "exec \"%s%s\"\n", name, CUSTOM_CFG);
        Cbuf_AddText(text);
    }
    Cbuf_Execute();
}

/* what an axis of the sticks does (of the arguments of the commands forward, look ...) */
static inline void JoystickConfig_SetAxis(JoystickConfig *self, const char *axis, int action)
{
    if (!stricmp(axis, "JOY1X")) self->m_iAxis[0] = action;
    else if (!stricmp(axis, "JOY1Y")) self->m_iAxis[1] = action;
    else if (!stricmp(axis, "JOY2X")) self->m_iAxis[2] = action;
    else if (!stricmp(axis, "JOY2Y")) self->m_iAxis[3] = action;
}
/* 1B6B30: JoystickConfig_SetForwardAxis */
void JoystickConfig_SetForwardAxis(JoystickConfig *self, const char *axis) { JoystickConfig_SetAxis(self, axis, JOYAXIS_FORWARD); }
/* 1B6BA0: JoystickConfig_SetLookAxis */
void JoystickConfig_SetLookAxis(JoystickConfig *self, const char *axis) { JoystickConfig_SetAxis(self, axis, JOYAXIS_LOOK); }
/* 1B6C10: JoystickConfig_SetSideAxis */
void JoystickConfig_SetSideAxis(JoystickConfig *self, const char *axis) { JoystickConfig_SetAxis(self, axis, JOYAXIS_SIDE); }
/* 1B6C80: JoystickConfig_SetTurnAxis */
void JoystickConfig_SetTurnAxis(JoystickConfig *self, const char *axis) { JoystickConfig_SetAxis(self, axis, JOYAXIS_TURN); }

static inline float JoystickConfig_GetAxis(const JoystickConfig *self, const gamepad_t *pad, int action)
{
    if (self->m_iAxis[0] == action) return pad->fX1;
    if (self->m_iAxis[1] == action) return pad->fY1;
    if (self->m_iAxis[2] == action) return pad->fX2;
    if (self->m_iAxis[3] == action) return pad->fY2;
    return 0;
}
/* 1B6CF0: JoystickConfig_GetForward */
float JoystickConfig_GetForward(JoystickConfig *self, const gamepad_t *pad) { return JoystickConfig_GetAxis(self, pad, JOYAXIS_FORWARD); }
/* 1B6D30: JoystickConfig_GetLook */
float JoystickConfig_GetLook(JoystickConfig *self, const gamepad_t *pad) { return JoystickConfig_GetAxis(self, pad, JOYAXIS_LOOK); }
/* 1B6D70: JoystickConfig_GetSide */
float JoystickConfig_GetSide(JoystickConfig *self, const gamepad_t *pad) { return JoystickConfig_GetAxis(self, pad, JOYAXIS_SIDE); }
/* 1B6DB0: JoystickConfig_GetTurn */
float JoystickConfig_GetTurn(JoystickConfig *self, const gamepad_t *pad) { return JoystickConfig_GetAxis(self, pad, JOYAXIS_TURN); }
