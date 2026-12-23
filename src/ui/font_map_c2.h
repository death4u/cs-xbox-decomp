#ifndef FONT_MAP_C2_H
#define FONT_MAP_C2_H
/* font_map_c2.h - the fonts of the game by number: std::map<int, CXBFont *>; 1 and 2 are the small and the big text of the HUD, the same font */
#include "xbfont_c2.h"
typedef struct FontNode_s { struct FontNode_s *left, *parent, *right; int number; CXBFont *font; byte color, isnil; } FontNode;
typedef struct { int number; CXBFont *font; } FontPair;
typedef struct { FontNode *node; byte inserted; } FontMapResult;
typedef struct { int allocator; FontNode *head; unsigned size; } FontMap;
GLOBAL(FontMap, g_FontMap);
FontMap *FontMap_Construct(FontMap *self);
void FontMap_Destruct(FontMap *self);
CXBFont **FontMap_Index(FontMap *self, const int *number);
FontNode **FontMap_InsertHint(FontMap *self, FontNode **result, FontNode *hint, const FontPair *value);
FontMapResult *FontMap_Insert(FontMap *self, FontMapResult *result, const FontPair *value);
FontNode **FontMap_EraseRange(FontMap *self, FontNode **result, FontNode *first, FontNode *last);
void FontMap_EraseSubtree(FontMap *self, FontNode *node);
/* the same code as for the other maps from a word to a word */
void *GpuMemMap_BuyHead(void);
void GpuMemMap_Decrement(FontNode **it);
void NameMap_Increment(FontNode **it);
FontNode **NameMap_InsertAt(FontMap *self, FontNode **result, byte addLeft, FontNode *where, const FontPair *value);
FontNode **NameMap_Erase(FontMap *self, FontNode **result, FontNode *node);
#endif
