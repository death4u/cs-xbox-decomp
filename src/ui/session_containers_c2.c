/* session_containers_c2.c - the std::vector instances of the network session (Visual C++ 7.1 library code, decompiled from default.xbe) */
#include "net_session_c2.h"
#define VECTOR_INSERT(V, T) \
T **V##_Insert(V *self, T **result, T *where, const T *value) \
{ \
    unsigned index = V##_Size(self) == 0 ? 0 : where - self->begin; \
    V##_InsertN(self, where, 1, value); \
    *result = self->begin + index; \
    return result; \
}
#define VECTOR_PUSHBACK(V, T) \
void V##_PushBack(V *self, const T *value) \
{ \
    T *where; \
    if (self->begin && V##_Size(self) < V##_Capacity(self)) { \
        V##_UninitializedFillN(self->end, 1, value); \
        self->end++; \
    } else V##_Insert(self, &where, self->end, value); \
}

/* --- games that were found */
/* 0F1CD0: HostVector_InsertN */
/* 0F27B0: HostVector_Fill */
/* 0F27D0: HostVector_CopyBackward */
/* 0F2880: HostVector_UninitializedFillN */
/* 0F28F0: HostVector_UninitializedCopy */
#define T HostInfo
#define VECTOR HostVector
#define FN(name) HostVector_##name
#include "stl_vector_c2.inc"
/* 0F1B50: HostVector_Insert */
VECTOR_INSERT(HostVector, HostInfo)
/* 0F18D0: HostVector_PushBack */
VECTOR_PUSHBACK(HostVector, HostInfo)
/* 0F1890: HostVector_IsEmpty */
byte HostVector_IsEmpty(const HostVector *self) { return HostVector_Size(self) == 0; }

/* --- players of the session */
/* 0F1FA0: NetPlayerVector_InsertN */
/* 0F27F0: NetPlayerVector_Fill */
/* 0F2810: NetPlayerVector_CopyBackward */
/* 0F28A0: NetPlayerVector_UninitializedFillN */
/* 0F2920: NetPlayerVector_UninitializedCopy */
#define T NetPlayer
#define VECTOR NetPlayerVector
#define FN(name) NetPlayerVector_##name
#include "stl_vector_c2.inc"
/* 0F1BC0: NetPlayerVector_Insert */
VECTOR_INSERT(NetPlayerVector, NetPlayer)
/* 0F1980: NetPlayerVector_PushBack */
VECTOR_PUSHBACK(NetPlayerVector, NetPlayer)
/* 0F1960: NetPlayerVector_Count */
int NetPlayerVector_Count(const NetPlayerVector *self) { return NetPlayerVector_Size(self); }

/* --- streams of the host */
/* 0F2240: ConnectionVector_InsertN */
/* 0F2830: ConnectionVector_Fill */
/* 0F2850: ConnectionVector_CopyBackward */
/* 0F28C0: ConnectionVector_UninitializedFillN */
/* 0F2950: ConnectionVector_UninitializedCopy */
#define T GameConnection
#define VECTOR ConnectionVector
#define FN(name) ConnectionVector_##name
#include "stl_vector_c2.inc"
/* 0F1C60: ConnectionVector_Insert */
VECTOR_INSERT(ConnectionVector, GameConnection)
/* 0F1A00: ConnectionVector_PushBack */
VECTOR_PUSHBACK(ConnectionVector, GameConnection)
/* 0F1C30: ConnectionVector_Count */
int ConnectionVector_Count(const ConnectionVector *self) { return ConnectionVector_Size(self); }

/* 0F1A90: ConnectionVector_Erase - the iterator that follows is the same place */
GameConnection **ConnectionVector_Erase(ConnectionVector *self, GameConnection **result, GameConnection *where)
{
    for (GameConnection *next = where + 1; next != self->end; next++) next[-1] = *next;
    self->end--;
    *result = where;
    return result;
}

/* 0F2780: ConnectionRange_FindAddress */
GameConnection **ConnectionRange_FindAddress(GameConnection **result, GameConnection *first, GameConnection *last, unsigned address)
{
    while (first != last && first->address.address != address) first++;
    *result = first;
    return result;
}

/* --- places kept for guests */
/* 0F2540: ReservationVector_InsertN */
/* 0F2980: ReservationVector_UninitializedCopy */
#define T Reservation
#define VECTOR ReservationVector
#define FN(name) ReservationVector_##name
#include "stl_vector_c2.inc"

/* 0F1AF0: ReservationVector_Erase */
Reservation **ReservationVector_Erase(ReservationVector *self, Reservation **result, Reservation *where)
{
    for (Reservation *next = where + 1; next != self->end; next++) next[-1] = *next;
    self->end--;
    *result = where;
    return result;
}

/* (inlined in GameSession_OnReserve) */
void ReservationVector_PushBack(ReservationVector *self, const Reservation *value)
{
    if (self->begin && ReservationVector_Size(self) < ReservationVector_Capacity(self)) *self->end++ = *value;
    else ReservationVector_InsertN(self, self->end, 1, value);
}
