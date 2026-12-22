/* utlrbtree_c2.h - CUtlRBTree (utlrbtree.h of the Valve tier libraries) as a C "template": define the RB_... names below and include
 * this file once per instance.  The nodes live in one growing array and refer to each other by index.
 *   RB_TREE      tree type { RB_LESS m_LessFunc; RB_NODE *m_pElements; int m_nAllocated, m_nGrowSize; RB_INDEX m_Root, m_NumElements, m_FirstFree,
 *                m_TotalElements; }
 *   RB_NODE      node type { RB_INDEX m_Left, m_Right, m_Parent, m_Tag; ... m_Data; }
 *   RB_INDEX, RB_INVALID, RB_LINK (index type as stored)   RB_ELEM  the type of m_Data
 *   RB_FN(name)  the name of a function of this instance
 *   RB_SENTINEL, RB_SENTINEL_READY  the static node that stands for "no node" and its guard
 *   RB_CONSTRUCT(elem)  default constructor of an element
 *   RB_DESTRUCT(elem)   its destructor; only if defined the instance has the functions that remove nodes */
enum { RB_RED = 0, RB_BLACK = 1 };

/* CUtlRBTree::Links: a node, or the black sentinel for RB_INVALID */
RB_NODE *RB_FN(Links)(RB_TREE *self, RB_INDEX i)
{
    if (!(RB_SENTINEL_READY & 1)) {
        RB_SENTINEL_READY |= 1;
        RB_SENTINEL.m_Left = RB_SENTINEL.m_Right = RB_SENTINEL.m_Parent = RB_INVALID;
        RB_SENTINEL.m_Tag = RB_BLACK;
    }
    return i != RB_INVALID ? &self->m_pElements[i] : (RB_NODE *)&RB_SENTINEL;
}
#define LEFT(i) (RB_FN(Links)(self, i)->m_Left)
#define RIGHT(i) (RB_FN(Links)(self, i)->m_Right)
#define PARENT(i) (RB_FN(Links)(self, i)->m_Parent)
#define COLOR(i) (RB_FN(Links)(self, i)->m_Tag)
#define NODE(i) (self->m_pElements[i])

/* CUtlRBTree::NewNode: from the free list, else at the end of the (grown) array */
RB_INDEX RB_FN(NewNode)(RB_TREE *self)
{
    RB_INDEX elem = self->m_FirstFree;
    if (elem == RB_INVALID) {
        if (self->m_nAllocated == self->m_TotalElements) {
            if (self->m_nGrowSize) self->m_nAllocated += self->m_nGrowSize;
            else self->m_nAllocated += self->m_nAllocated ? self->m_nAllocated : 1;
            unsigned size = self->m_nAllocated * sizeof(RB_NODE);
            self->m_pElements = self->m_pElements ? realloc(self->m_pElements, size) : malloc(size);
        }
        elem = self->m_TotalElements++;
    } else {
        self->m_FirstFree = RIGHT(elem);
    }
    RB_CONSTRUCT(&NODE(elem).m_Data);
    return elem;
}

/* CUtlRBTree::RotateLeft */
void RB_FN(RotateLeft)(RB_TREE *self, RB_INDEX elem)
{
    RB_INDEX rightchild = RIGHT(elem);
    NODE(elem).m_Right = LEFT(rightchild);
    if (LEFT(rightchild) != RB_INVALID) NODE(LEFT(rightchild)).m_Parent = elem;
    if (rightchild != RB_INVALID) NODE(rightchild).m_Parent = PARENT(elem);
    if (elem == self->m_Root) self->m_Root = rightchild;
    else if (LEFT(PARENT(elem)) == elem) NODE(PARENT(elem)).m_Left = rightchild;
    else NODE(PARENT(elem)).m_Right = rightchild;
    NODE(rightchild).m_Left = elem;
    if (elem != RB_INVALID) NODE(elem).m_Parent = rightchild;
}

/* CUtlRBTree::RotateRight */
void RB_FN(RotateRight)(RB_TREE *self, RB_INDEX elem)
{
    RB_INDEX leftchild = LEFT(elem);
    NODE(elem).m_Left = RIGHT(leftchild);
    if (RIGHT(leftchild) != RB_INVALID) NODE(RIGHT(leftchild)).m_Parent = elem;
    if (leftchild != RB_INVALID) NODE(leftchild).m_Parent = PARENT(elem);
    if (elem == self->m_Root) self->m_Root = leftchild;
    else if (RIGHT(PARENT(elem)) == elem) NODE(PARENT(elem)).m_Right = leftchild;
    else NODE(PARENT(elem)).m_Left = leftchild;
    NODE(leftchild).m_Right = elem;
    if (elem != RB_INVALID) NODE(elem).m_Parent = leftchild;
}

/* CUtlRBTree::InsertRebalance */
void RB_FN(InsertRebalance)(RB_TREE *self, RB_INDEX elem)
{
    while (elem != self->m_Root && COLOR(PARENT(elem)) == RB_RED) {
        RB_INDEX parent = PARENT(elem);
        RB_INDEX grandparent = PARENT(parent);
        int isLeft = LEFT(PARENT(parent)) == parent;
        RB_INDEX uncle = isLeft ? RIGHT(grandparent) : LEFT(grandparent);
        if (COLOR(uncle) == RB_RED) {
            NODE(parent).m_Tag = RB_BLACK;
            NODE(uncle).m_Tag = RB_BLACK;
            NODE(grandparent).m_Tag = RB_RED;
            elem = grandparent;
            continue;
        }
        /* an inner grandchild first becomes an outer one */
        if (isLeft ? RIGHT(PARENT(elem)) == elem : LEFT(PARENT(elem)) == elem) {
            elem = parent;
            if (isLeft) RB_FN(RotateLeft)(self, elem);
            else RB_FN(RotateRight)(self, elem);
            parent = PARENT(elem);
            grandparent = PARENT(parent);
        }
        NODE(parent).m_Tag = RB_BLACK;
        NODE(grandparent).m_Tag = RB_RED;
        if (isLeft) RB_FN(RotateRight)(self, grandparent);
        else RB_FN(RotateLeft)(self, grandparent);
    }
    NODE(self->m_Root).m_Tag = RB_BLACK;
}

/* CUtlRBTree::InsertAt */
RB_INDEX RB_FN(InsertAt)(RB_TREE *self, RB_INDEX parent, byte leftchild)
{
    RB_INDEX i = RB_FN(NewNode)(self);
    NODE(i).m_Parent = parent;
    NODE(i).m_Left = NODE(i).m_Right = RB_INVALID;
    NODE(i).m_Tag = RB_RED;
    if (parent == RB_INVALID) self->m_Root = i;
    else if (leftchild) NODE(parent).m_Left = i;
    else NODE(parent).m_Right = i;
    RB_FN(InsertRebalance)(self, i);
    self->m_NumElements++;
    return i;
}

/* the first half of CUtlRBTree::Insert: a new node in the right place; the caller copies the element into it */
RB_INDEX RB_FN(InsertNode)(RB_TREE *self, const RB_ELEM *insert)
{
    RB_INDEX parent = RB_INVALID, i = self->m_Root;
    byte leftchild = 0;
    while (i != RB_INVALID) {
        parent = i;
        leftchild = self->m_LessFunc(insert, &NODE(i).m_Data) != 0;
        i = leftchild ? LEFT(i) : RIGHT(i);
    }
    return RB_FN(InsertAt)(self, parent, leftchild);
}

/* CUtlRBTree::Find (RB_INVALID: not there) */
RB_INDEX RB_FN(Find)(RB_TREE *self, const RB_ELEM *search)
{
    RB_INDEX i = self->m_Root;
    while (i != RB_INVALID) {
        if (self->m_LessFunc(search, &NODE(i).m_Data)) i = LEFT(i);
        else if (self->m_LessFunc(&NODE(i).m_Data, search)) i = RIGHT(i);
        else break;
    }
    return i;
}
#ifdef RB_DESTRUCT
/* CUtlRBTree::RemoveRebalance */
void RB_FN(RemoveRebalance)(RB_TREE *self, RB_INDEX elem)
{
    while (elem != self->m_Root && COLOR(elem) == RB_BLACK) {
        RB_INDEX parent = PARENT(elem);
        int isLeft = elem == LEFT(parent);
        RB_INDEX sibling = isLeft ? RIGHT(parent) : LEFT(parent);
        if (COLOR(sibling) == RB_RED) {
            NODE(sibling).m_Tag = RB_BLACK;
            NODE(parent).m_Tag = RB_RED;
            if (isLeft) RB_FN(RotateLeft)(self, parent);
            else RB_FN(RotateRight)(self, parent);
            parent = PARENT(elem);      /* parent and sibling may have changed */
            sibling = isLeft ? RIGHT(parent) : LEFT(parent);
        }
        if (COLOR(LEFT(sibling)) == RB_BLACK && COLOR(RIGHT(sibling)) == RB_BLACK) {
            if (sibling != RB_INVALID) NODE(sibling).m_Tag = RB_RED;
            elem = parent;
            continue;
        }
        if (COLOR(isLeft ? RIGHT(sibling) : LEFT(sibling)) == RB_BLACK) {
            NODE(isLeft ? LEFT(sibling) : RIGHT(sibling)).m_Tag = RB_BLACK;
            NODE(sibling).m_Tag = RB_RED;
            if (isLeft) RB_FN(RotateRight)(self, sibling);
            else RB_FN(RotateLeft)(self, sibling);
            parent = PARENT(elem);
            sibling = isLeft ? RIGHT(parent) : LEFT(parent);
        }
        NODE(sibling).m_Tag = COLOR(parent);
        NODE(parent).m_Tag = RB_BLACK;
        NODE(isLeft ? RIGHT(sibling) : LEFT(sibling)).m_Tag = RB_BLACK;
        if (isLeft) RB_FN(RotateLeft)(self, parent);
        else RB_FN(RotateRight)(self, parent);
        elem = self->m_Root;
    }
    NODE(elem).m_Tag = RB_BLACK;
}

/* the node takes the place of elem below its parent */
static void RB_FN(ReplaceChild)(RB_TREE *self, RB_INDEX elem, RB_INDEX node)
{
    if (elem == self->m_Root) self->m_Root = node;
    else if (LEFT(PARENT(elem)) == elem) NODE(PARENT(elem)).m_Left = node;
    else NODE(PARENT(elem)).m_Right = node;
}

/* CUtlRBTree::RemoveAt: unlink the node, destroy the element, put the node into the free list */
void RB_FN(RemoveAt)(RB_TREE *self, RB_INDEX elem)
{
    if (elem == RB_INVALID) return;
    RB_INDEX y = elem;      /* the node that really leaves the tree: elem or its successor */
    if (LEFT(elem) != RB_INVALID && RIGHT(elem) != RB_INVALID) {
        y = RIGHT(elem);
        while (LEFT(y) != RB_INVALID) y = LEFT(y);
    }
    RB_INDEX x = LEFT(y) != RB_INVALID ? LEFT(y) : RIGHT(y);
    if (x != RB_INVALID) NODE(x).m_Parent = PARENT(y);
    RB_FN(ReplaceChild)(self, y, x);
    RB_LINK ycolor = COLOR(y);
    if (y != elem) {        /* the successor replaces elem */
        NODE(y).m_Parent = PARENT(elem);
        NODE(y).m_Right = RIGHT(elem);
        NODE(y).m_Left = LEFT(elem);
        RB_FN(ReplaceChild)(self, elem, y);
        if (LEFT(y) != RB_INVALID) NODE(LEFT(y)).m_Parent = y;
        if (RIGHT(y) != RB_INVALID) NODE(RIGHT(y)).m_Parent = y;
        NODE(y).m_Tag = COLOR(elem);
    }
    if (x != RB_INVALID && ycolor == RB_BLACK) RB_FN(RemoveRebalance)(self, x);

    RB_DESTRUCT(&NODE(elem).m_Data);
    NODE(elem).m_Left = elem;       /* its own child: a free node */
    NODE(elem).m_Right = self->m_FirstFree;
    self->m_FirstFree = elem;
    self->m_NumElements--;
}

/* CUtlRBTree::RemoveAll: every node goes to the free list */
void RB_FN(RemoveAll)(RB_TREE *self)
{
    RB_INDEX next = RB_INVALID;
    for (RB_INDEX i = self->m_TotalElements - 1; i >= 0; i--) {
        if (LEFT(i) != i) RB_DESTRUCT(&NODE(i).m_Data);
        NODE(i).m_Right = next;
        NODE(i).m_Left = i;
        next = i;
    }
    self->m_Root = RB_INVALID;
    self->m_NumElements = 0;
    self->m_FirstFree = self->m_TotalElements ? 0 : RB_INVALID;
}
#endif
#undef LEFT
#undef RIGHT
#undef PARENT
#undef COLOR
#undef NODE
