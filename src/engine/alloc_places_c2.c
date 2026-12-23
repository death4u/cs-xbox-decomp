/* alloc_places_c2.c - a debugging aid that is not used any more: how many bytes were allocated at which place ("file(line)") of the
 * program; the command x_alloclocations prints it, smallest first, and begins again (decompiled from default.xbe) */
#include "resource_c2.h"
typedef struct { CString place; int bytes; } AllocPlace;
typedef struct AllocPlaceNode_s { struct AllocPlaceNode_s *left, *parent, *right; AllocPlace value; byte color, isnil; } AllocPlaceNode;
typedef struct { AllocPlaceNode *node; byte inserted; } AllocPlaceResult;
_Static_assert(sizeof(AllocPlaceNode) == 0x30, "AllocPlaceNode");
GLOBAL(StdTree *, g_pAllocPlaces);              /* 552340: std::map<std::string, int> */
void Con_Printf(const char *format, ...);
void MapSI_Destruct(StdTree *self);             /* 013660: ~map<string, int>() */
void AllocPlaces_New(void);
void AllocPlaces_Print(void);
StdTree *AllocPlaces_Construct(StdTree *self);
void AllocPlaces_Destruct(StdTree *self);
void AllocPlaces_EraseSubtree(StdTree *self, AllocPlaceNode *node);
void *AllocPlaces_EraseRange(StdTree *self, AllocPlaceNode **result, AllocPlaceNode *first, AllocPlaceNode *last);

static void CopyPlace(AllocPlace *to, const AllocPlace *from)
{
    CString_Init(&to->place);
    MStr_AssignSub(&to->place, &from->place, 0, ~0u);
    to->bytes = from->bytes;
}

/* the places sorted by the number of bytes: a std::set with that order (sic: of places with equal numbers only one gets in) */
/* 0C9480: AllocPlaces_Insert */
/* 0C9540: AllocPlaces_InsertAt */
/* 0C96E0: AllocPlaces_EraseRange */
/* 0C9760: AllocPlaces_Erase */
#define NODE AllocPlaceNode
#define FN(name) AllocPlaces_##name
#define DESTROY_VALUE(node) CString_Free(&(node)->value.place)
#define TREE_WITH_INSERT
#define VALUE AllocPlace
#define INSERT_RESULT AllocPlaceResult
#define NODE_KEY(node) (node)->value.bytes
#define VALUE_KEY(v) (v)->bytes
#define COPY_VALUE(node, v) CopyPlace(&(node)->value, v)
#include "../cl_dll/stl_tree_c2.inc"

/* 0C9A50: AllocPlaces_EraseSubtree */
void AllocPlaces_EraseSubtree(StdTree *self, AllocPlaceNode *node)
{
    while (!node->isnil) {
        AllocPlaceNode *left;
        AllocPlaces_EraseSubtree(self, node->right);
        left = node->left;
        CString_Free(&node->value.place);
        free(node);
        node = left;
    }
}

/* 0C9450: AllocPlaces_Construct */
StdTree *AllocPlaces_Construct(StdTree *self)
{
    AllocPlaceNode *head = AllocPlaces_BuyHead();
    self->head = head;
    head->isnil = TRUE;
    head->left = head->parent = head->right = head;
    self->size = 0;
    return self;
}

/* 0C9410: AllocPlaces_Destruct */
void AllocPlaces_Destruct(StdTree *self)
{
    AllocPlaceNode *head = self->head, *unused;
    AllocPlaces_EraseRange(self, &unused, head->left, head);
    if (self->head) free(self->head);
    self->head = NULL;
    self->size = 0;
}

static void DeletePlaces(void)
{
    StdTree *places = g_pAllocPlaces;
    if (places) {
        MapSI_Destruct(places);
        free(places);
    }
    g_pAllocPlaces = NULL;
}

/* 0C92F0: AllocPlaces_New */
void AllocPlaces_New(void)
{
    StdTree *places;
    DeletePlaces();
    places = malloc(sizeof *places);
    g_pAllocPlaces = places ? AllocPlaces_Construct(places) : NULL;
}

/* 0C9340: AllocPlaces_Print */
void AllocPlaces_Print(void)
{
    StdTree sorted;
    AllocPlaceNode *it;
    AllocPlaceResult unused;
    int total = 0;
    AllocPlaces_Construct(&sorted);
    for (it = ((AllocPlaceNode *)g_pAllocPlaces->head)->left; it != g_pAllocPlaces->head; AllocPlaces_Increment(&it)) {
        AllocPlace place;
        total += it->value.bytes;
        CopyPlace(&place, &it->value);
        AllocPlaces_Insert(&sorted, &unused, &place);
        CString_Free(&place.place);
    }
    for (it = ((AllocPlaceNode *)sorted.head)->left; it != sorted.head; AllocPlaces_Increment(&it))
        Con_Printf("Number Bytes: %d  Location: %s\n", it->value.bytes, CString_Text(&it->value.place));
    Con_Printf("Total Number Bytes: %d\n", total);
    AllocPlaces_Destruct(&sorted);
}

/* 0C8C70: X_AllocLocations_f (sic: the places are thrown away before they are printed) */
void X_AllocLocations_f(void)
{
    AllocPlaces_New();
    AllocPlaces_Print();
    DeletePlaces();
}
