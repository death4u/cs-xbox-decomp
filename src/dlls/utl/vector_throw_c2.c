/* vector_throw_c2.c - std::vector::_Xlen, one copy for all vector types (Visual C++ 7.1 library code, decompiled from default.xbe) */
#include "utlvector_c2.h"
typedef struct { int allocator; union { char buffer[16]; char *pointer; } u; unsigned size, capacity; } StdString;     /* capacity < 16: in the buffer */
typedef struct { void *vtable; const char *what; int doFree; StdString message; } StdLogicError;     /* std::logic_error and std::length_error */
extern char length_error_vftable[], length_error_throwInfo[];     /* 328540, 367AFC */
StdString *StdString_Assign(StdString *self, const char *text, unsigned length);
StdLogicError *StdLogicError_Construct(StdLogicError *self, const StdString *message);
void CxxThrowException(void *object, void *throwInfo);

/* 125A60: SpotVector_ThrowTooLong (std::vector<T>::_Xlen of every T; nothing in the game catches it) */
void SpotVector_ThrowTooLong(void)
{
    StdString message;
    StdLogicError error;
    message.capacity = sizeof(message.u.buffer) - 1;
    message.size = 0;
    message.u.buffer[0] = '\0';
    StdString_Assign(&message, "vector<T> too long", 18);
    StdLogicError_Construct(&error, &message);
    error.vtable = length_error_vftable;
    CxxThrowException(&error, length_error_throwInfo);     /* does not return */
}
