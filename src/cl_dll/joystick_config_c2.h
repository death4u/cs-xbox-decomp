#ifndef JOYSTICK_CONFIG_C2_H
#define JOYSTICK_CONFIG_C2_H
/* joystick_config_c2.h - Xbox: the layouts of the sticks and buttons, and the std::map<std::string, std::string> that holds the
 * layouts the user changed (name of the .cfg file, its text) */
#include "studio_mesh_c2.h"
#include "../xfile/msvc_stl_w9.h"
#include "gamepad_c2.h"
typedef struct { msvc_string first, second; } StringPair;
typedef struct StringNode { struct StringNode *left, *parent, *right; StringPair pair; byte color, isnil; } StringNode;     /* 0C, 44, 45 */
typedef struct { StringNode *node; byte inserted; } StringMapResult;
_Static_assert(sizeof(msvc_string) == 0x1C && __builtin_offsetof(StringNode, color) == 0x44, "StringNode");
enum { JOYAXIS_NONE, JOYAXIS_FORWARD, JOYAXIS_LOOK, JOYAXIS_SIDE, JOYAXIS_TURN };
GLOBAL(StdTree, g_CustomConfigs);            /* 56D6DC */
StringNode **StringMap_Find(StdTree *self, StringNode **result, const msvc_string *key);
msvc_string *StringMap_Index(StdTree *self, const msvc_string *key);
StringNode *StringMap_BuyHead(void);
void *StringMap_EraseRange(StdTree *self, StringNode **result, StringNode *first, StringNode *last);
void StringPair_Destruct(StringPair *self);
#endif
