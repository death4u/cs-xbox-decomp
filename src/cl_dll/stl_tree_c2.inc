/* stl_tree_c2.inc: the red-black tree behind std::set and std::map (Dinkumware, Visual C++ 7.1), see MESH_TREE.
   Before including: #define TREE the tree type, NODE its node type, FN(name) the function name, COPY_VALUE(dest, src) constructs a
   value in a new node, DESTROY_NODE(node) destroys the value of a node (the node itself is freed here).
   #define TREE_WITH_INSERT for the functions that also need KEY(value), a pointer to the key, INSERT_RESULT and VALUE.
   The length_error / out_of_range exceptions are left out. */
NODE *FN(Min)(NODE *node)
{
    while (!node->left->isNil) node = node->left;
    return node;
}

NODE *FN(Max)(NODE *node)
{
    while (!node->right->isNil) node = node->right;
    return node;
}

/* iterator++ */
void FN(Increment)(NODE **it)
{
    NODE *node = *it;
    if (node->isNil) return;
    if (!node->right->isNil) {
        *it = FN(Min)(node->right);
        return;
    }
    for (node = node->parent; !node->isNil && *it == node->right; node = node->parent) *it = node;
    *it = node;
}

/* iterator--; from the end to the last node */
void FN(Decrement)(NODE **it)
{
    NODE *node = *it;
    if (node->isNil) {
        *it = node->right;
        return;
    }
    if (!node->left->isNil) {
        *it = FN(Max)(node->left);
        return;
    }
    for (node = node->parent; !node->isNil && *it == node->left; node = node->parent) *it = node;
    if (!node->isNil) *it = node;               /* the first node stays */
}

/* the right child takes the place of node */
void FN(RotateLeft)(TREE *self, NODE *node)
{
    NODE *child = node->right;
    node->right = child->left;
    if (!child->left->isNil) child->left->parent = node;
    child->parent = node->parent;
    if (node == self->head->parent) self->head->parent = child;
    else if (node == node->parent->left) node->parent->left = child;
    else node->parent->right = child;
    child->left = node;
    node->parent = child;
}

/* the left child takes the place of node */
void FN(RotateRight)(TREE *self, NODE *node)
{
    NODE *child = node->left;
    node->left = child->right;
    if (!child->right->isNil) child->right->parent = node;
    child->parent = node->parent;
    if (node == self->head->parent) self->head->parent = child;
    else if (node == node->parent->right) node->parent->right = child;
    else node->parent->left = child;
    child->right = node;
    node->parent = child;
}

/* a node for the head; the caller sets isNil */
NODE *FN(BuyHead)(void)
{
    NODE *node = malloc(sizeof(NODE));
    if (node) node->left = node->parent = node->right = NULL;
    node->black = true;
    node->isNil = false;
    return node;
}

/* remove one node, *result is the next one */
NODE **FN(Erase)(TREE *self, NODE **result, NODE *node)
{
    NODE *next = node, *fix, *fixParent;         /* fix: the subtree that moves up, perhaps one black node short */
    FN(Increment)(&next);
    if (node->left->isNil || node->right->isNil) {
        fix = node->left->isNil ? node->right : node->left;
        fixParent = node->parent;
        if (!fix->isNil) fix->parent = fixParent;
        if (self->head->parent == node) self->head->parent = fix;
        else if (fixParent->left == node) fixParent->left = fix;
        else fixParent->right = fix;
        if (self->head->left == node) self->head->left = fix->isNil ? fixParent : FN(Min)(fix);
        if (self->head->right == node) self->head->right = fix->isNil ? fixParent : FN(Max)(fix);
    } else {                                    /* two children: the next node takes its place */
        fix = next->right;
        node->left->parent = next;
        next->left = node->left;
        if (next == node->right) {
            fixParent = next;
        } else {
            fixParent = next->parent;
            if (!fix->isNil) fix->parent = fixParent;
            fixParent->left = fix;
            next->right = node->right;
            node->right->parent = next;
        }
        if (self->head->parent == node) self->head->parent = next;
        else if (node->parent->left == node) node->parent->left = next;
        else node->parent->right = next;
        next->parent = node->parent;
        bool black = next->black;
        next->black = node->black;
        node->black = black;
    }
    if (node->black) {                          /* restore the equal number of black nodes on all paths */
        for (; fix != self->head->parent && fix->black; fix = fixParent, fixParent = fixParent->parent) {
            NODE *sibling;
            if (fix == fixParent->left) {
                sibling = fixParent->right;
                if (!sibling->black) {
                    sibling->black = true;
                    fixParent->black = false;
                    FN(RotateLeft)(self, fixParent);
                    sibling = fixParent->right;
                }
                if (sibling->isNil) continue;
                if (sibling->left->black && sibling->right->black) {
                    sibling->black = false;
                    continue;
                }
                if (sibling->right->black) {
                    sibling->left->black = true;
                    sibling->black = false;
                    FN(RotateRight)(self, sibling);
                    sibling = fixParent->right;
                }
                sibling->black = fixParent->black;
                fixParent->black = true;
                sibling->right->black = true;
                FN(RotateLeft)(self, fixParent);
                break;
            } else {
                sibling = fixParent->left;
                if (!sibling->black) {
                    sibling->black = true;
                    fixParent->black = false;
                    FN(RotateRight)(self, fixParent);
                    sibling = fixParent->left;
                }
                if (sibling->isNil) continue;
                if (sibling->right->black && sibling->left->black) {
                    sibling->black = false;
                    continue;
                }
                if (sibling->left->black) {
                    sibling->right->black = true;
                    sibling->black = false;
                    FN(RotateLeft)(self, sibling);
                    sibling = fixParent->left;
                }
                sibling->black = fixParent->black;
                fixParent->black = true;
                sibling->left->black = true;
                FN(RotateRight)(self, fixParent);
                break;
            }
        }
        fix->black = true;
    }
    DESTROY_NODE(node);
    free(node);
    if (self->size > 0) self->size--;
    *result = next;
    return result;
}

/* remove [first, last); all nodes at once when that is the whole tree */
NODE **FN(EraseRange)(TREE *self, NODE **result, NODE *first, NODE *last)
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
NODE *FN(BuyNode)(NODE *left, NODE *parent, NODE *right, const VALUE *value, bool black)
{
    NODE *node = malloc(sizeof(NODE));
    if (node) {
        node->left = left;
        node->parent = parent;
        node->right = right;
        COPY_VALUE(&node->value, value);
        node->black = black;
        node->isNil = false;
    }
    return node;
}

/* hang a new red node below where, then repair the colours */
NODE **FN(InsertAt)(TREE *self, NODE **result, bool addLeft, NODE *where, const VALUE *value)
{
    NODE *head = self->head, *node = FN(BuyNode)(head, where, head, value, false);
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
    for (NODE *red = node; !red->parent->black;) {
        NODE *parent = red->parent, *grand = parent->parent;
        bool parentIsLeft = parent == grand->left;
        NODE *uncle = parentIsLeft ? grand->right : grand->left;
        if (!uncle->black) {
            parent->black = true;
            uncle->black = true;
            grand->black = false;
            red = grand;
        } else if (parentIsLeft) {
            if (red == parent->right) {
                red = parent;
                FN(RotateLeft)(self, red);
            }
            red->parent->black = true;
            red->parent->parent->black = false;
            FN(RotateRight)(self, red->parent->parent);
        } else {
            if (red == parent->left) {
                red = parent;
                FN(RotateRight)(self, red);
            }
            red->parent->black = true;
            red->parent->parent->black = false;
            FN(RotateLeft)(self, red->parent->parent);
        }
    }
    head->parent->black = true;
    *result = node;
    return result;
}

/* insert a value unless its key exists; result: the node with the key */
INSERT_RESULT *FN(Insert)(TREE *self, INSERT_RESULT *result, const VALUE *value)
{
    NODE *where = self->head, *node = where->parent, *before, *added;
    bool addLeft = true;
    while (!node->isNil) {
        where = node;
        addLeft = *KEY(value) < *KEY(&node->value);
        node = addLeft ? node->left : node->right;
    }
    before = where;
    if (addLeft && where != self->head->left) FN(Decrement)(&before);
    if ((addLeft && where == self->head->left) || *KEY(&before->value) < *KEY(value)) {
        FN(InsertAt)(self, &added, addLeft, where, value);
        result->node = added;
        result->inserted = true;
    } else {
        result->node = before;
        result->inserted = false;
    }
    return result;
}
#undef TREE_WITH_INSERT
#undef KEY
#undef INSERT_RESULT
#undef VALUE
#endif
#undef TREE
#undef NODE
#undef FN
#undef COPY_VALUE
#undef DESTROY_NODE
