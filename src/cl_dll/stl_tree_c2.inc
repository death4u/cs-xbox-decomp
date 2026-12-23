/* stl_tree_c2.inc: the red-black tree behind std::set and std::map (Dinkumware, Visual C++ 7.1) for a StdTree.
   Before including: #define NODE the node type (left, parent, right, the value, color, isnil), FN(name) the function name,
   DESTROY_VALUE(node) destroys the value of a node (the node itself is freed here).
   #define TREE_WITH_INSERT for the functions that also need VALUE, NODE_KEY(node), VALUE_KEY(value), COPY_VALUE(node, value), which
   constructs the value of a new node, and INSERT_RESULT { node, inserted }; optionally KEY_LESS(a, b), the order of the keys.
   The length_error / out_of_range exceptions are left out. */
NODE *FN(Min)(NODE *node)
{
    while (!node->left->isnil) node = node->left;
    return node;
}

NODE *FN(Max)(NODE *node)
{
    while (!node->right->isnil) node = node->right;
    return node;
}

/* iterator++ */
void FN(Increment)(NODE **it)
{
    NODE *node = *it;
    if (node->isnil) return;
    if (!node->right->isnil) {
        *it = FN(Min)(node->right);
        return;
    }
    for (node = node->parent; !node->isnil && *it == node->right; node = node->parent) *it = node;
    *it = node;
}

/* iterator--; from the end to the last node */
void FN(Decrement)(NODE **it)
{
    NODE *node = *it;
    if (node->isnil) {
        *it = node->right;
        return;
    }
    if (!node->left->isnil) {
        *it = FN(Max)(node->left);
        return;
    }
    for (node = node->parent; !node->isnil && *it == node->left; node = node->parent) *it = node;
    if (!node->isnil) *it = node;               /* the first node stays */
}

/* the right child takes the place of node */
void FN(RotateLeft)(StdTree *self, NODE *node)
{
    NODE *head = self->head, *child = node->right;
    node->right = child->left;
    if (!child->left->isnil) child->left->parent = node;
    child->parent = node->parent;
    if (node == head->parent) head->parent = child;
    else if (node == node->parent->left) node->parent->left = child;
    else node->parent->right = child;
    child->left = node;
    node->parent = child;
}

/* the left child takes the place of node */
void FN(RotateRight)(StdTree *self, NODE *node)
{
    NODE *head = self->head, *child = node->left;
    node->left = child->right;
    if (!child->right->isnil) child->right->parent = node;
    child->parent = node->parent;
    if (node == head->parent) head->parent = child;
    else if (node == node->parent->right) node->parent->right = child;
    else node->parent->left = child;
    child->right = node;
    node->parent = child;
}

/* a node for the head; the caller sets isnil */
NODE *FN(BuyHead)(void)
{
    NODE *node = malloc(sizeof(NODE));
    if (node) node->left = node->parent = node->right = NULL;
    node->color = TREE_BLACK;
    node->isnil = FALSE;
    return node;
}

/* remove one node, *result is the next one */
NODE **FN(Erase)(StdTree *self, NODE **result, NODE *node)
{
    NODE *head = self->head, *next = node;
    NODE *fix, *fixParent;                      /* fix: the subtree that moves up, perhaps one black node short */
    FN(Increment)(&next);
    if (node->left->isnil || node->right->isnil) {
        fix = node->left->isnil ? node->right : node->left;
        fixParent = node->parent;
        if (!fix->isnil) fix->parent = fixParent;
        if (head->parent == node) head->parent = fix;
        else if (fixParent->left == node) fixParent->left = fix;
        else fixParent->right = fix;
        if (head->left == node) head->left = fix->isnil ? fixParent : FN(Min)(fix);
        if (head->right == node) head->right = fix->isnil ? fixParent : FN(Max)(fix);
    } else {                                    /* two children: the next node takes its place */
        fix = next->right;
        node->left->parent = next;
        next->left = node->left;
        if (next == node->right) {
            fixParent = next;
        } else {
            fixParent = next->parent;
            if (!fix->isnil) fix->parent = fixParent;
            fixParent->left = fix;
            next->right = node->right;
            node->right->parent = next;
        }
        if (head->parent == node) head->parent = next;
        else if (node->parent->left == node) node->parent->left = next;
        else node->parent->right = next;
        next->parent = node->parent;
        byte color = next->color;
        next->color = node->color;
        node->color = color;
    }
    if (node->color == TREE_BLACK) {           /* restore the equal number of black nodes on all paths */
        for (; fix != head->parent && fix->color == TREE_BLACK; fix = fixParent, fixParent = fixParent->parent) {
            NODE *sibling;
            if (fix == fixParent->left) {
                sibling = fixParent->right;
                if (sibling->color == TREE_RED) {
                    sibling->color = TREE_BLACK;
                    fixParent->color = TREE_RED;
                    FN(RotateLeft)(self, fixParent);
                    sibling = fixParent->right;
                }
                if (sibling->isnil) continue;
                if (sibling->left->color == TREE_BLACK && sibling->right->color == TREE_BLACK) {
                    sibling->color = TREE_RED;
                    continue;
                }
                if (sibling->right->color == TREE_BLACK) {
                    sibling->left->color = TREE_BLACK;
                    sibling->color = TREE_RED;
                    FN(RotateRight)(self, sibling);
                    sibling = fixParent->right;
                }
                sibling->color = fixParent->color;
                fixParent->color = TREE_BLACK;
                sibling->right->color = TREE_BLACK;
                FN(RotateLeft)(self, fixParent);
                break;
            } else {
                sibling = fixParent->left;
                if (sibling->color == TREE_RED) {
                    sibling->color = TREE_BLACK;
                    fixParent->color = TREE_RED;
                    FN(RotateRight)(self, fixParent);
                    sibling = fixParent->left;
                }
                if (sibling->isnil) continue;
                if (sibling->right->color == TREE_BLACK && sibling->left->color == TREE_BLACK) {
                    sibling->color = TREE_RED;
                    continue;
                }
                if (sibling->left->color == TREE_BLACK) {
                    sibling->right->color = TREE_BLACK;
                    sibling->color = TREE_RED;
                    FN(RotateLeft)(self, sibling);
                    sibling = fixParent->left;
                }
                sibling->color = fixParent->color;
                fixParent->color = TREE_BLACK;
                sibling->left->color = TREE_BLACK;
                FN(RotateRight)(self, fixParent);
                break;
            }
        }
        fix->color = TREE_BLACK;
    }
    DESTROY_VALUE(node);
    free(node);
    if (self->size > 0) self->size--;
    *result = next;
    return result;
}

/* remove [first, last); all nodes at once when that is the whole tree */
void *FN(EraseRange)(StdTree *self, NODE **result, NODE *first, NODE *last)
{
    NODE *head = self->head;
    if (first == head->left && last == head) {
        FN(EraseSubtree)(self, head->parent);
        head->parent = head;
        self->size = 0;
        head->left = head;
        head->right = head;
        *result = head->left;
        return result;
    }
    while (first != last) {
        NODE *node = first, *unused;
        FN(Increment)(&first);
        FN(Erase)(self, &unused, node);
    }
    *result = first;
    return result;
}

#ifdef TREE_WITH_INSERT
#ifndef KEY_LESS
#define KEY_LESS(a, b) ((a) < (b))
#endif
NODE *FN(BuyNode)(NODE *left, NODE *parent, NODE *right, const VALUE *value, byte color)
{
    NODE *node = malloc(sizeof(NODE));
    if (node) {
        node->left = left;
        node->parent = parent;
        node->right = right;
        COPY_VALUE(node, value);
        node->color = color;
        node->isnil = FALSE;
    }
    return node;
}

/* hang a new red node below where, then repair the colours */
NODE **FN(InsertAt)(StdTree *self, NODE **result, byte addLeft, NODE *where, const VALUE *value)
{
    NODE *head = self->head, *node = FN(BuyNode)(head, where, head, value, TREE_RED);
    self->size++;
    if (where == head) {                        /* the first node */
        head->parent = node;
        head->left = node;
        head->right = node;
    } else if (addLeft) {
        where->left = node;
        if (where == head->left) head->left = node;
    } else {
        where->right = node;
        if (where == head->right) head->right = node;
    }
    for (NODE *red = node; red->parent->color == TREE_RED;) {
        NODE *parent = red->parent, *grand = parent->parent;
        bool_t parentIsLeft = parent == grand->left;
        NODE *uncle = parentIsLeft ? grand->right : grand->left;
        if (uncle->color == TREE_RED) {
            parent->color = TREE_BLACK;
            uncle->color = TREE_BLACK;
            grand->color = TREE_RED;
            red = grand;
        } else if (parentIsLeft) {
            if (red == parent->right) {
                red = parent;
                FN(RotateLeft)(self, red);
            }
            red->parent->color = TREE_BLACK;
            red->parent->parent->color = TREE_RED;
            FN(RotateRight)(self, red->parent->parent);
        } else {
            if (red == parent->left) {
                red = parent;
                FN(RotateRight)(self, red);
            }
            red->parent->color = TREE_BLACK;
            red->parent->parent->color = TREE_RED;
            FN(RotateLeft)(self, red->parent->parent);
        }
    }
    head->parent->color = TREE_BLACK;
    *result = node;
    return result;
}

/* insert a value unless its key exists; result: the node with the key */
INSERT_RESULT *FN(Insert)(StdTree *self, INSERT_RESULT *result, const VALUE *value)
{
    NODE *head = self->head, *where = head, *node = head->parent, *before, *added;
    byte addLeft = TRUE;
    while (!node->isnil) {
        where = node;
        addLeft = KEY_LESS(VALUE_KEY(value), NODE_KEY(node));
        node = addLeft ? node->left : node->right;
    }
    before = where;
    if (addLeft && where != head->left) FN(Decrement)(&before);
    if ((addLeft && where == head->left) || KEY_LESS(NODE_KEY(before), VALUE_KEY(value))) {
        FN(InsertAt)(self, &added, addLeft, where, value);
        result->node = added;
        result->inserted = TRUE;
    } else {
        result->node = before;
        result->inserted = FALSE;
    }
    return result;
}
#undef TREE_WITH_INSERT
#undef NODE_KEY
#undef VALUE_KEY
#undef COPY_VALUE
#undef INSERT_RESULT
#undef VALUE
#undef KEY_LESS
#endif
#undef NODE
#undef FN
#undef DESTROY_VALUE
