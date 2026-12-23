/* sxdir_w9.h - the SXWad directory: std::map<std::string, sxwad_entry_t> (MSVC 7.1 _Tree) and the vector<string>
 * of entry names, as instantiated at 0x1FCC80-0x1FD9E0 */
#ifndef SXDIR_W9_H
#define SXDIR_W9_H
#include "sxwad_w9.h"
typedef struct { void *alval; msvc_string *first, *last, *end; } msvc_strvec;
typedef struct { msvc_string key; sxwad_entry_t val; } sxdir_pair_t;
typedef struct { sxwad_node_t *it; unsigned char inserted; } sxdir_pairib_t;

sxwad_node_t *SXDir_BuyHead(void);
sxwad_node_t *SXDir_BuyNode(sxwad_node_t *larg, sxwad_node_t *parg, sxwad_node_t *rarg, const sxdir_pair_t *val, char color);
sxwad_node_t *SXDir_ConstructNode(sxwad_node_t *n, sxwad_node_t *larg, sxwad_node_t *parg, sxwad_node_t *rarg, const sxdir_pair_t *val, char color);
void SXDir_Lrotate(sxwad_node_t *where, sxwad_map_t *m);
void SXDir_Rrotate(sxwad_node_t *where, sxwad_map_t *m);
sxwad_node_t *SXDir_Max(sxwad_node_t *n);
sxwad_node_t *SXDir_Min(sxwad_node_t *n);
void SXDir_Dec(sxwad_node_t **it);
void SXDir_Inc(sxwad_node_t **it);
void SXDir_EraseTree(sxwad_map_t *m, sxwad_node_t *root);
sxwad_node_t **SXDir_InsertAt(sxwad_map_t *m, sxwad_node_t *where, sxwad_node_t **out, int addleft, const sxdir_pair_t *val);
sxwad_node_t **SXDir_Erase(sxwad_map_t *m, sxwad_node_t **out, sxwad_node_t *where);
sxwad_node_t **SXDir_EraseRange(sxwad_map_t *m, sxwad_node_t **out, sxwad_node_t *first, sxwad_node_t *last);
sxdir_pairib_t *SXDir_Insert(sxwad_map_t *m, sxdir_pairib_t *out, const sxdir_pair_t *val);
sxwad_node_t **SXDir_InsertHint(sxwad_map_t *m, sxwad_node_t **out, sxwad_node_t *where, const sxdir_pair_t *val);
void MStr_Tidy(msvc_string *s);

void SXNames_Resize(sxwad_t *w, unsigned n, msvc_string val);
msvc_string **SXNames_EraseRange(msvc_strvec *v, msvc_string **out, msvc_string *first, msvc_string *last);
void MStr_DestroyRange(msvc_string *first, msvc_string *last);
msvc_string *MStr_CopyRange(msvc_string *first, msvc_string *dest, msvc_string *last);
#define SXNames_Destroy MStr_DestroyRange
void VecStr_InsertN(void *v, msvc_string *where, unsigned n, const msvc_string *val);   /* 0DD570 */
#endif
