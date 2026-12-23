/* sockaddr_c2.c - an internet address of the Xbox Live code */
#include "xonline_c2.h"
unsigned short htons_xb(int port);
/* 0B9150: SockAddr_Set */
SockAddr *SockAddr_Set(SockAddr *self, const unsigned *address, int port)
{
    memset(self, 0, sizeof(SockAddr));
    self->family = 2;                      /* AF_INET */
    self->address = *address;
    self->port = htons_xb(port);
    return self;
}
