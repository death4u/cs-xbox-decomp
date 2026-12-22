/* utlrbtree_c2.h - CUtlRBTree (utlrbtree.h of the Valve tier libraries) as a C "template": define the RB_... names below and include
 * this file once per instance.  The nodes live in one growing array and refer to each other by index.
 *   RB_TREE      tree type { RB_LESS m_LessFunc; RB_NODE *m_pElements; int m_nAllocated, m_nGrowSize; RB_INDEX m_Root, m_NumElements, m_FirstFree,
 *                m_TotalElements; }
 *   RB_NODE      node type { RB_INDEX m_Left, m_Right, m_Parent, m_Tag; ... m_Data; }
 *   RB_INDEX, RB_INVALID, RB_LINK (index type as stored)   RB_ELEM  the type of m_Data
 *   RB_FN(name)  the name of a function of this instance
 *   RB_SENTINEL, RB_SENTINEL_READY  the static node that stands for "no node" and its guard
 *   RB_CONSTRUCT(elem)  default constructor of an element */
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
#undef LEFT
#undef RIGHT
#undef PARENT
#undef COLOR
#undef NODE
