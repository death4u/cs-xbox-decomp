/* sxdir_w9.c - the SXWad directory map<string, sxwad_entry_t> (MSVC 7.1 <xtree>) and its name vector (agent w9).
 * The map compares keys with basic_string::compare (bytewise, then by length). */
#include "sxdir_w9.h"
void *malloc(unsigned n);
void free(void *p);
void Sys_Error(const char *fmt, ...);

#define NIL(n) ((n)->isnil)
#define RED 0
#define BLACK 1
/* key < string s */
static int key_less(const msvc_string *a, const msvc_string *b)
{
    return MStr_Compare(a, 0, a->size, MSTR(b), b->size) < 0;
}

/* 1FCC80: SXDir_Index (ecx = key) - map::operator[]: the entry of key, inserted (zeroed) if missing */
sxwad_entry_t *SXDir_Index(sxwad_map_t *m, const msvc_string *key)
{
    sxwad_node_t *where = SXDir_LowerBound(m, key), *it;
    sxdir_pair_t pair;
    if (where == m->head || MStr_Compare(key, 0, key->size, MSTR(&where->key), where->key.size) < 0) {
        MSTR_INIT(&pair.key);
        MStr_AssignSub(&pair.key, key, 0, 0xFFFFFFFFu);
        pair.val.offset = 0; pair.val.csize = 0; pair.val.size = 0;
        it = *SXDir_InsertHint(m, &it, where, &pair);
        if (pair.key.res >= 16 && pair.key.bx.ptr) free(pair.key.bx.ptr);
        return &it->val;
    }
    return &where->val;
}

/* 1FCD70: SXDir_Find (esi = m, eax = key, ebx = out) - map::find */
sxwad_node_t **SXDir_Find(sxwad_map_t *m, const msvc_string *key, sxwad_node_t **out)
{
    sxwad_node_t *where = SXDir_LowerBound(m, key);
    if (where != m->head && MStr_Compare(key, 0, key->size, MSTR(&where->key), where->key.size) >= 0) {
        *out = where;
        return out;
    }
    *out = m->head;
    return out;
}

/* 1FCDD0: MStr_Tidy (esi = s) - basic_string::_Tidy(true): frees the buffer, empty again */
void MStr_Tidy(msvc_string *s)
{
    if (s->res >= 16 && s->bx.ptr) free(s->bx.ptr);
    s->res = 15;
    s->size = 0;
    s->bx.buf[0] = 0;
}

/* 1FCE00: SXNames_Resize (edi = w's vector, ecx = n; val by value, destroyed here) - vector<string>::resize */
void SXNames_Resize(sxwad_t *w, unsigned n, msvc_string val)
{
    msvc_strvec *v = (msvc_strvec *)w;
    msvc_string *it;
    unsigned cur = v->first ? (unsigned)(v->last - v->first) : 0;
    if (cur < n)
        VecStr_InsertN(v, v->last, n - (v->first ? (unsigned)(v->last - v->first) : 0), &val);
    else if (v->first && n < (unsigned)(v->last - v->first))
        SXNames_EraseRange(v, &it, v->first + n, v->last);
    if (val.res >= 16 && val.bx.ptr) free(val.bx.ptr);
}

/* 1FCEE0: SXDir_InsertHint (ecx = m, eax = val, esi = out) - map::insert(hint, val) */
sxwad_node_t **SXDir_InsertHint(sxwad_map_t *m, sxwad_node_t **out, sxwad_node_t *where, const sxdir_pair_t *val)
{
    sxwad_node_t *next;
    sxdir_pairib_t r;
    if (m->size == 0)
        return SXDir_InsertAt(m, m->head, out, 1, val);
    if (where == m->head->left) {
        if (key_less(&val->key, &where->key))
            return SXDir_InsertAt(m, where, out, 1, val);
    } else if (where == m->head) {
        if (MStr_Less(&m->head->right->key, &val->key))
            return SXDir_InsertAt(m, m->head->right, out, 0, val);
    } else {
        if (MStr_Less(&val->key, &where->key)) {
            next = where;
            SXDir_Dec(&next);
            if (MStr_Less(&next->key, &val->key)) {
                if (NIL(next->right)) return SXDir_InsertAt(m, next, out, 0, val);
                return SXDir_InsertAt(m, where, out, 1, val);
            }
        }
        if (MStr_Less(&where->key, &val->key)) {
            next = where;
            SXDir_Inc(&next);
            if (next == m->head || MStr_Less(&val->key, &next->key)) {
                if (NIL(where->right)) return SXDir_InsertAt(m, where, out, 0, val);
                return SXDir_InsertAt(m, next, out, 1, val);
            }
        }
    }
    *out = SXDir_Insert(m, &r, val)->it;
    return out;
}

/* 1FD060: SXNames_EraseRange - vector<string>::erase(first, last) */
msvc_string **SXNames_EraseRange(msvc_strvec *v, msvc_string **out, msvc_string *first, msvc_string *last)
{
    if (first != last) {
        msvc_string *end = MStr_CopyRange(last, first, v->last);
        MStr_DestroyRange(end, v->last);
        v->last = end;
    }
    *out = first;
    return out;
}

/* 1FD0B0: SXDir_Insert (ebx = out) - map::insert(val): pair<iterator, inserted> */
sxdir_pairib_t *SXDir_Insert(sxwad_map_t *m, sxdir_pairib_t *out, const sxdir_pair_t *val)
{
    sxwad_node_t *try_ = m->head->parent, *where = m->head, *it;
    int addleft = 1;
    while (!NIL(try_)) {
        where = try_;
        addleft = key_less(&val->key, &try_->key);
        try_ = addleft ? try_->left : try_->right;
    }
    it = where;
    if (addleft) {
        if (it == m->head->left) {
            out->it = *SXDir_InsertAt(m, where, &it, 1, val);
            out->inserted = 1;
            return out;
        }
        SXDir_Dec(&it);
    }
    if (key_less(&it->key, &val->key)) {
        out->it = *SXDir_InsertAt(m, where, &it, addleft, val);
        out->inserted = 1;
        return out;
    }
    out->it = it;
    out->inserted = 0;
    return out;
}

/* 1FD1B0: SXDir_EraseRange (esi = m) - map::erase(first, last); all of it at once when that is the whole map */
sxwad_node_t **SXDir_EraseRange(sxwad_map_t *m, sxwad_node_t **out, sxwad_node_t *first, sxwad_node_t *last)
{
    sxwad_node_t *it, *tmp;
    if (first == m->head->left && last == m->head) {
        SXDir_EraseTree(m, m->head->parent);
        m->head->parent = m->head;
        m->size = 0;
        m->head->left = m->head;
        m->head->right = m->head;
        *out = m->head->left;
        return out;
    }
    while (first != last) {
        it = first;
        SXDir_Inc(&first);
        SXDir_Erase(m, &tmp, it);
    }
    *out = first;
    return out;
}

/* 1FD230: SXDir_InsertAt (edi = m, ecx = where) - _Tree::_Insert: links a new red node under where and rebalances */
sxwad_node_t **SXDir_InsertAt(sxwad_map_t *m, sxwad_node_t *where, sxwad_node_t **out, int addleft, const sxdir_pair_t *val)
{
    sxwad_node_t *n, *p, *w;
    if (m->size >= 0x6666665) Sys_Error("map/set<T> too long");
    n = SXDir_BuyNode(m->head, where, m->head, val, RED);
    m->size++;
    if (where == m->head) {
        m->head->parent = n;
        m->head->left = n;
        m->head->right = n;
    } else if (addleft) {
        where->left = n;
        if (where == m->head->left) m->head->left = n;
    } else {
        where->right = n;
        if (where == m->head->right) m->head->right = n;
    }
    for (p = n; p->parent->color == RED; ) {
        if (p->parent == p->parent->parent->left) {
            w = p->parent->parent->right;
            if (w->color == RED) {
                p->parent->color = BLACK;
                w->color = BLACK;
                p->parent->parent->color = RED;
                p = p->parent->parent;
            } else {
                if (p == p->parent->right) {
                    p = p->parent;
                    SXDir_Lrotate(p, m);
                }
                p->parent->color = BLACK;
                p->parent->parent->color = RED;
                SXDir_Rrotate(p->parent->parent, m);
            }
        } else {
            w = p->parent->parent->left;
            if (w->color == RED) {
                p->parent->color = BLACK;
                w->color = BLACK;
                p->parent->parent->color = RED;
                p = p->parent->parent;
            } else {
                if (p == p->parent->left) {
                    p = p->parent;
                    SXDir_Rrotate(p, m);
                }
                p->parent->color = BLACK;
                p->parent->parent->color = RED;
                SXDir_Lrotate(p->parent->parent, m);
            }
        }
    }
    m->head->parent->color = BLACK;
    *out = n;
    return out;
}

/* 1FD3D0: SXDir_LowerBound (eax = m, edi = key) - the first node whose key is not less than key */
sxwad_node_t *SXDir_LowerBound(sxwad_map_t *m, const msvc_string *key)
{
    sxwad_node_t *where = m->head, *p = m->head->parent;
    while (!NIL(p)) {
        if (MStr_Compare(&p->key, 0, p->key.size, MSTR(key), key->size) < 0)
            p = p->right;
        else {
            where = p;
            p = p->left;
        }
    }
    return where;
}

/* 1FD420: SXDir_Erase - _Tree::erase(where): unlinks the node, rebalances, frees it; out = the next node */
sxwad_node_t **SXDir_Erase(sxwad_map_t *m, sxwad_node_t **out, sxwad_node_t *where)
{
    sxwad_node_t *fix, *fixparent, *erased = where, *p = where, *root;
    char c;
    if (NIL(where)) Sys_Error("invalid map/set<T> iterator");
    SXDir_Inc(&where);
    if (NIL(p->left)) fix = p->right;
    else if (NIL(p->right)) fix = p->left;
    else {
        p = where;
        fix = p->right;
    }
    if (p == erased) {
        fixparent = erased->parent;
        if (!NIL(fix)) fix->parent = fixparent;
        if (m->head->parent == erased) m->head->parent = fix;
        else if (fixparent->left == erased) fixparent->left = fix;
        else fixparent->right = fix;
        if (m->head->left == erased) m->head->left = NIL(fix) ? fixparent : SXDir_Min(fix);
        if (m->head->right == erased) m->head->right = NIL(fix) ? fixparent : SXDir_Max(fix);
    } else {
        erased->left->parent = p;
        p->left = erased->left;
        if (p == erased->right)
            fixparent = p;
        else {
            fixparent = p->parent;
            if (!NIL(fix)) fix->parent = fixparent;
            fixparent->left = fix;
            p->right = erased->right;
            erased->right->parent = p;
        }
        if (m->head->parent == erased) m->head->parent = p;
        else if (erased->parent->left == erased) erased->parent->left = p;
        else erased->parent->right = p;
        p->parent = erased->parent;
        c = p->color; p->color = erased->color; erased->color = c;
    }
    if (erased->color == BLACK) {
        root = m->head->parent;
        for (; fix != m->head->parent && fix->color == BLACK; fix = fixparent, fixparent = fixparent->parent) {
            if (fix == fixparent->left) {
                p = fixparent->right;
                if (p->color == RED) {
                    p->color = BLACK;
                    fixparent->color = RED;
                    SXDir_Lrotate(fixparent, m);
                    p = fixparent->right;
                }
                if (NIL(p)) continue;
                if (p->left->color == BLACK && p->right->color == BLACK) {
                    p->color = RED;
                    continue;
                }
                if (p->right->color == BLACK) {
                    p->left->color = BLACK;
                    p->color = RED;
                    SXDir_Rrotate(p, m);
                    p = fixparent->right;
                }
                p->color = fixparent->color;
                fixparent->color = BLACK;
                p->right->color = BLACK;
                SXDir_Lrotate(fixparent, m);
                break;
            } else {
                p = fixparent->left;
                if (p->color == RED) {
                    p->color = BLACK;
                    fixparent->color = RED;
                    SXDir_Rrotate(fixparent, m);
                    p = fixparent->left;
                }
                if (NIL(p)) continue;
                if (p->right->color == BLACK && p->left->color == BLACK) {
                    p->color = RED;
                    continue;
                }
                if (p->left->color == BLACK) {
                    p->right->color = BLACK;
                    p->color = RED;
                    SXDir_Lrotate(p, m);
                    p = fixparent->left;
                }
                p->color = fixparent->color;
                fixparent->color = BLACK;
                p->left->color = BLACK;
                SXDir_Rrotate(fixparent, m);
                break;
            }
        }
        (void)root;
        fix->color = BLACK;
    }
    MStr_Tidy(&erased->key);
    free(erased);
    if (m->size > 0) m->size--;
    *out = where;
    return out;
}

/* 1FD710: SXDir_Lrotate (ecx = where) */
void SXDir_Lrotate(sxwad_node_t *where, sxwad_map_t *m)
{
    sxwad_node_t *p = where->right;
    where->right = p->left;
    if (!NIL(p->left)) p->left->parent = where;
    p->parent = where->parent;
    if (where == m->head->parent) m->head->parent = p;
    else if (where == where->parent->left) where->parent->left = p;
    else where->parent->right = p;
    p->left = where;
    where->parent = p;
}

/* 1FD770: SXDir_Rrotate (ecx = where) */
void SXDir_Rrotate(sxwad_node_t *where, sxwad_map_t *m)
{
    sxwad_node_t *p = where->left;
    where->left = p->right;
    if (!NIL(p->right)) p->right->parent = where;
    p->parent = where->parent;
    if (where == m->head->parent) m->head->parent = p;
    else if (where == where->parent->right) where->parent->right = p;
    else where->parent->left = p;
    p->right = where;
    where->parent = p;
}

/* 1FD7D0: SXDir_BuyHead - the head node (black, links set by the caller) */
sxwad_node_t *SXDir_BuyHead(void)
{
    sxwad_node_t *n = malloc(sizeof(sxwad_node_t));
    if (n) n->left = 0;
    if (&n->parent) n->parent = 0;
    if (&n->right) n->right = 0;
    n->color = BLACK;
    n->isnil = 0;
    return n;
}

/* 1FD810: SXDir_BuyNode */
sxwad_node_t *SXDir_BuyNode(sxwad_node_t *larg, sxwad_node_t *parg, sxwad_node_t *rarg, const sxdir_pair_t *val, char color)
{
    sxwad_node_t *n = malloc(sizeof(sxwad_node_t));
    if (n) SXDir_ConstructNode(n, larg, parg, rarg, val, color);
    return n;
}

/* 1FD8A0: SXDir_EraseTree (ecx = m) - frees a subtree without rebalancing */
void SXDir_EraseTree(sxwad_map_t *m, sxwad_node_t *root)
{
    sxwad_node_t *p = root, *next;
    while (!NIL(p)) {
        SXDir_EraseTree(m, p->right);
        next = p->left;
        MStr_Tidy(&p->key);
        if (p) free(p);
        p = next;
    }
}

/* 1FD8E0: SXDir_Max (eax = n) */
sxwad_node_t *SXDir_Max(sxwad_node_t *n)
{
    while (!NIL(n->right)) n = n->right;
    return n;
}

/* 1FD900: SXDir_Min (eax = n) */
sxwad_node_t *SXDir_Min(sxwad_node_t *n)
{
    while (!NIL(n->left)) n = n->left;
    return n;
}

/* 1FD920: SXDir_Dec (edx = it) - --iterator */
void SXDir_Dec(sxwad_node_t **it)
{
    sxwad_node_t *p = *it, *q;
    if (NIL(p)) {
        *it = p->right;
        return;
    }
    if (!NIL(p->left)) {
        q = p->left;
        while (!NIL(q->right)) q = q->right;
        *it = q;
        return;
    }
    q = p->parent;
    while (!NIL(q) && *it == q->left) {
        *it = q;
        q = q->parent;
    }
    if (!NIL(q)) *it = q;
}

/* 1FD980: SXDir_Inc (edx = it) - ++iterator */
void SXDir_Inc(sxwad_node_t **it)
{
    sxwad_node_t *p = *it, *q;
    if (NIL(p)) return;
    if (!NIL(p->right)) {
        q = p->right;
        while (!NIL(q->left)) q = q->left;
        *it = q;
        return;
    }
    q = p->parent;
    while (!NIL(q) && *it == q->right) {
        *it = q;
        q = q->parent;
    }
    *it = q;
}

/* 1FD9E0: SXDir_ConstructNode (esi = n, eax = larg, ecx = parg, edx = rarg) */
sxwad_node_t *SXDir_ConstructNode(sxwad_node_t *n, sxwad_node_t *larg, sxwad_node_t *parg, sxwad_node_t *rarg, const sxdir_pair_t *val, char color)
{
    n->parent = parg;
    n->left = larg;
    n->right = rarg;
    MSTR_INIT(&n->key);
    MStr_AssignSub(&n->key, &val->key, 0, 0xFFFFFFFFu);
    n->val = val->val;
    n->color = color;
    n->isnil = 0;
    return n;
}
