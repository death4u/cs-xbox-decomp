/* stl_range_c2.inc: the element loops of std::vector for one plain struct (for vectors whose InsertN lives in another file; otherwise
   use stl_vector_c2.inc).  Before including: #define T element type, FN(name) the function name. */
/* construct copies; the original also skips the elements when dest is NULL */
T *FN(UninitializedCopy)(const T *first, const T *last, T *dest)
{
    for (; first != last; first++, dest++)
        if (dest) *dest = *first;
    return dest;
}

void FN(UninitializedFillN)(T *dest, unsigned count, const T *value)
{
    for (; count > 0; count--, dest++)
        if (dest) *dest = *value;
}

void FN(Fill)(T *first, T *last, const T *value)
{
    for (; first != last; first++) *first = *value;
}

T *FN(CopyBackward)(const T *first, const T *last, T *destEnd)
{
    while (last != first) *--destEnd = *--last;
    return destEnd;
}
#undef T
#undef FN
