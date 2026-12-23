/* secure_c2.c - the download of the security module from Valve's "secure master" servers */
#include "secure_c2.h"
#undef CL_Packet_N                        /* this is the function itself */
#undef MD5Update
void MD5Update(MD5Context_t *ctx, const byte *data, unsigned len);          /* 041220: data in eax (cl_w15.h calls it with three stack arguments) */
void CL_Packet_N(void);
void MSG_WriteLong(sizebuf_t *sb, int c);                   /* 03E000 */
void MSG_WriteString(sizebuf_t *sb, const char *s);         /* 03E030 */
void MSG_WriteBits(unsigned data, int numbits);             /* 03E220 */
int MSG_ReadOneBit(void);                                   /* 03E4D0 */
int MSG_ReadShort(void);                                    /* 03E960 */
int MSG_ReadBuf(int size, void *buf);                       /* 03EA50 */
const char *COM_SkipPath(const char *pathname);             /* 03EDF0 */
void COM_WriteFile(const char *filename, const void *data, int len);     /* 03F340 */
byte *COM_LoadFile(const char *path, int usehunk, int *length);          /* 03F540 */
char *eng_COM_Parse(char *data);                                /* 03EF80 */
void COM_UnMunge2(void *data, int len, int seq);             /* 040330 */
int NET_GetPacket(int sock);                                /* 06C7C0 */
int RandomLong(int low, int high);                          /* 07AB40 */
void Sleep_xb(int milliseconds);
int _snprintf(char *buf, unsigned size, const char *format, ...);
double Sys_FloatTime(void);                                 /* 0AC240 */
char *strcpy(char *dest, const char *src);
int strncmp(const char *a, const char *b, unsigned n);
GLOBAL(char, eng_com_token[1024]);                              /* 747DC0 */
GLOBAL(int, com_argc);
GLOBAL(char **, com_argv);
typedef struct { int nCurOutputBit; byte *pOutByte; sizebuf_t *pbuf; } bf_write_t;
GLOBAL(bf_write_t, bfwrite);                                /* 4319C0 */
/* it returns whether the address could be resolved; cl_w15.h has it without a result */
#define ResolveAddress(s, adr) ((int (*)(const char *, netadr_t *))NET_StringToAdr)(s, adr)
#define NS_SERVER 1
#define PORT_SECURE_MASTER 27012
#define SECURE_MAX_RETRIES 8
#define SECURE_MASTER "gridmaster.valvesoftware.com:27012"
#define SECURE_PROTOCOL 0x43210004
static inline void MSG_WriteBuf(sizebuf_t *sb, const void *buf, int size) { Q_memcpy(SZ_GetSpace(sb, size), buf, size); }
static inline int SameAddress(const netadr_t *a, const netadr_t *b)
{
    if (a->type != b->type) return 0;
    if (a->type == 1) return 1;           /* loopback */
    return a->type == 3 && a->ip[0] == b->ip[0] && a->ip[1] == b->ip[1] && a->ip[2] == b->ip[2] && a->ip[3] == b->ip[3] && a->port == b->port;
}
static inline int NextToken(char **data) { return *data = eng_COM_Parse(*data), eng_com_token[0] != 0; }

/* 0B1DB0: Secure_NextMaster - the last server becomes the first */
void Secure_NextMaster(void)
{
    secureadr_t *first = g_secureMasters, *previous, *last;
    if (!first || !first->next) return;
    for (previous = first, last = first->next; last->next; last = last->next) previous = last;
    previous->next = last->next;
    last->next = first;
    g_secureMasters = last;
}

/* 0B1DF0: Secure_AddMaster */
void Secure_AddMaster(const netadr_t *adr)
{
    secureadr_t *master;
    for (master = g_secureMasters; master; master = master->next)
        if (SameAddress(&master->adr, adr)) return;
    master = malloc(sizeof(secureadr_t));
    if (!master) Sys_Error("Error allocating %i bytes for secure master address.", (int)sizeof(secureadr_t));
    Q_memset(master, 0, sizeof(secureadr_t));
    master->adr = *adr;
    master->next = g_secureMasters;
    g_secureMasters = master;
}

/* 0B1F30: Secure_LoadMasters - the blocks Secure { address : port ... } of woncomm.lst */
void Secure_LoadMasters(void)
{
    char filename[260], address[256], full[64];
    netadr_t adr;
    int count = 0, skip, arg, port;
    char *data, *text;
    if (g_secureMasters) return;
    strcpy(filename, COM_CheckParm("-steam") ? "steamcomm.lst" : "woncomm.lst");
    arg = COM_CheckParm("-comm");
    if (arg && arg < com_argc - 1) {
        Q_strncpyInline(filename, com_argv[arg + 1], sizeof(filename) - 1);
        filename[sizeof(filename) - 1] = 0;
    }
    text = data = (char *)COM_LoadFile(filename, 5, NULL);
    if (text) {
        while (NextToken(&data)) {
            skip = Q_strcasecmp(eng_com_token, "Secure") != 0;
            if (!NextToken(&data) || Q_strcasecmp(eng_com_token, "{")) break;
            while (NextToken(&data) && Q_strcasecmp(eng_com_token, "}")) {
                _snprintf(address, sizeof(address), "%s", eng_com_token);
                if (!NextToken(&data) || Q_strcasecmp(eng_com_token, ":") || !NextToken(&data)) break;
                port = Q_atoi(eng_com_token);
                if (!port) port = PORT_SECURE_MASTER;
                _snprintf(full, sizeof(full), "%s:%i", address, port);
                if (!ResolveAddress(full, &adr))
                    skip = 1;                     /* sic: the rest of the block is ignored as well */
                else if (!skip) {
                    Secure_AddMaster(&adr);
                    count++;
                }
            }
        }
    }
    if (!count && ResolveAddress(SECURE_MASTER, &adr)) Secure_AddMaster(&adr);
    if (text) free(text);
}

/* 0B2490: Secure_PickMaster - a random one of the list becomes the first */
void Secure_PickMaster(void)
{
    secureadr_t *master;
    int count = 0;
    if (!g_secureMasters) Secure_LoadMasters();
    for (master = g_secureMasters; master; master = master->next) count++;
    if (count < 2) return;
    for (int i = RandomLong(0, 50); i > 0; i--) Secure_NextMaster();
}

/* 0B24E0: Secure_VerifyModule - asks whether the module with this checksum is current; md5 NULL: go on asking */
void Secure_VerifyModule(const byte *md5)
{
    if (md5) {
        Q_memcpy(g_secure.md5, md5, 16);
        g_secure.challenge = RandomLong(0, 0xFFFFFFF);
        g_secure.lastrequest = -9999;
        g_secure.retries = 0;
        g_secure.state = SECURE_VERIFY;
        Secure_PickMaster();
    }
    if (g_secure.state != SECURE_VERIFY) return;
    if (!g_secureMasters) {
        g_secure.state = SECURE_INVALID;
        return;
    }
    if (g_secure.lastrequest + 2.0 > Sys_FloatTime()) return;
    if (g_secure.retries > SECURE_MAX_RETRIES) {
        g_secure.state = SECURE_INVALID;
        return;
    }
    byte data[32];
    sizebuf_t msg = { .buffername = "CL_ISMV", .data = data, .maxsize = sizeof(data) };
    MSG_WriteLong(&msg, -1);
    MSG_WriteByteInline(&msg, 'M');
    MSG_WriteByteInline(&msg, 0);
    MSG_WriteLong(&msg, g_secure.challenge);
    MSG_WriteBuf(&msg, g_secure.md5, 16);
    NET_SendPacket(NS_CLIENT, msg.cursize, msg.data, g_secureMasters->adr);
    g_secure.lastrequest = Sys_FloatTime();
    g_secure.retries++;
}

/* 0B2690: Secure_ReadUpdateAddress - an address hidden in every other bit of the message, and its checksum; false if that is wrong */
int Secure_ReadUpdateAddress(netadr_t *adr)
{
    byte data[16];
    sizebuf_t msg = { .buffername = "UPDATE Temp", .data = data, .maxsize = sizeof(data) };
    unsigned key = 0xFA37BC42, check;
    int sum;
    MSG_StartBitReading(&net_message);
    bfwrite.nCurOutputBit = 0;
    bfwrite.pOutByte = data;
    bfwrite.pbuf = &msg;
    for (int i = 0; i < 48; i++) {
        key += MSG_ReadOneBit();
        MSG_WriteBits(MSG_ReadOneBit(), 1);
    }
    MSG_EndBitReadingInline(&net_message);
    if (!(msg.flags & 2)) {               /* MSG_EndBitWriting */
        *bfwrite.pOutByte &= 0xFF >> (8 - bfwrite.nCurOutputBit);
        SZ_GetSpace(&msg, 1);
        bfwrite.nCurOutputBit = 0;
        bfwrite.pOutByte = NULL;
        bfwrite.pbuf = NULL;
    }
    adr->type = 3;                        /* IP */
    adr->ip[0] = data[0];
    adr->ip[1] = data[1];
    adr->ip[2] = data[2];
    adr->ip[3] = data[3];
    adr->port = data[4] | data[5] << 8;
    sum = MSG_ReadShort() & 0xFFFF;
    check = ((data[2] << 8 | data[0]) << 16) + adr->port;
    check = check * check >> 8 & 0xFFFF;
    return (check ^ key) == (sum ^ key);
}

/* 0B2890: CL_Packet_N - an answer of the server: 'N' to Secure_VerifyModule, 'K' during a download */
void CL_Packet_N(void)
{
    const char *command;
    int c, zero, size, received;
    byte *block;
    msg_readcount = 0;
    msg_badread = 0;
    if (MSG_ReadLong() != -1) return;
    c = (signed char)MSG_ReadByte();
    zero = MSG_ReadByte();
    if (zero != 0) return;                /* also at the end of the message */
    if (c == 'N') {
        if (g_secure.state == SECURE_VERIFY && MSG_ReadLong() == g_secure.challenge) g_secure.state = MSG_ReadByte() ? SECURE_VALID : SECURE_INVALID;
        return;
    }
    if (c != 'K' || !Secure_IsDownloading()) return;
    g_secure.retries = 0;
    g_secure.lastrequest = Sys_FloatTime() + g_secureDelay - 4.0;
    command = MSG_ReadString();
    if (strncmp(command, "BLOCK", 5) == 0) {
        size = MSG_ReadShort();
        if (g_secure.state != SECURE_NEXT) g_secure.state = SECURE_ABORT;
        received = g_secure.received;
        block = g_secure.buffer + received;
        MSG_ReadBuf(size, block);         /* sic: the size is not checked */
        COM_UnMunge2(block, size, g_secure.challenge);
        g_secure.received = received + size;
    } else if (strncmp(command, "FINISH", 6) == 0) {
        if (g_secure.state == SECURE_NEXT) g_secure.state = SECURE_COMPLETE;
    } else if (strncmp(command, "ACCEPT", 6) == 0) {
        g_secure.challenge = MSG_ReadLong();
        if (g_secure.state == SECURE_CHALLENGE) g_secure.state = SECURE_GET;
    } else if (strncmp(command, "FILE", 4) == 0) {
        if (g_secure.state == SECURE_GET) {
            g_secure.state = SECURE_NEXT;
            g_secure.size = MSG_ReadLong();
            MSG_ReadBuf(16, g_secure.md5);
            g_secureInterval = MSG_ReadLong();
            if (Secure_ReadUpdateAddress(&g_secureUpdateAdr)) {
                if (g_secure.cached && g_secure.result && g_secure.size == g_secure.cached->size && Q_memeqInline(g_secure.md5, g_secure.cached->md5, 16)) {
                    g_secure.result->size = g_secure.cached->size;       /* we have it */
                    Q_memcpy(g_secure.result->md5, g_secure.md5, 16);
                    g_secure.result->data = NULL;
                } else {
                    g_secure.buffer = malloc(g_secure.size);
                    if (g_secure.buffer) return;
                }
            }
        }
        g_secure.state = SECURE_ABORT;
    } else if (strncmp(command, "ABORT", 5) == 0)
        g_secure.state = SECURE_FAILED;
    else
        g_secure.state = SECURE_ABORT;
}

/* 0B2C80: Secure_IsDownloading */
int Secure_IsDownloading(void) { return g_secure.state > SECURE_IDLE && g_secure.state < SECURE_FAILED; }

/* 0B2CA0: Secure_FinishDownload - the buffer goes to the result if its checksum is right */
void Secure_FinishDownload(void)
{
    if (g_secure.state == SECURE_COMPLETE) {
        MD5Context_t context;
        byte digest[16];
        Q_memset(&context, 0, sizeof(context));
        context.buf[0] = 0x67452301;
        context.buf[1] = 0xEFCDAB89;
        context.buf[2] = 0x98BADCFE;
        context.buf[3] = 0x10325476;
        context.bits[0] = context.bits[1] = 0;
        MD5Update(&context, g_secure.buffer, g_secure.size);
        MD5Final(digest, &context);
        if (!Q_memeqInline(digest, g_secure.md5, 16)) {
            free(g_secure.buffer);
            g_secure.buffer = NULL;
        } else if (g_secure.result) {
            g_secure.result->size = g_secure.size;
            g_secure.result->data = g_secure.buffer;
            Q_memcpy(g_secure.result->md5, g_secure.md5, 16);
        }
    } else if (g_secure.buffer) {
        free(g_secure.buffer);
        g_secure.buffer = NULL;
    }
    g_secure.state = SECURE_IDLE;
}

/* 0B2E10: Secure_SendRequest - what the state of the download needs, again after four seconds without an answer */
void Secure_SendRequest(void)
{
    char info[32];
    int arg;
    if (!g_secureMasters || !Secure_IsDownloading()) return;
    if (g_secure.lastrequest + 4.0 > Sys_FloatTime()) return;
    if (g_secure.retries > SECURE_MAX_RETRIES) {
        g_secure.state = SECURE_FAILED;
        return;
    }
    net_message.flags &= ~2;              /* SZ_Clear */
    net_message.cursize = 0;
    MSG_WriteLong(&net_message, -1);
    MSG_WriteByteInline(&net_message, 'J');
    MSG_WriteByteInline(&net_message, 0);
    switch (g_secure.state) {
    case SECURE_CHALLENGE:
        MSG_WriteString(&net_message, "CHALLENGE");
        break;
    case SECURE_GET:
        MSG_WriteString(&net_message, "GET");
        MSG_WriteLong(&net_message, g_secure.challenge);
        MSG_WriteString(&net_message, g_secure.filename);
        MSG_WriteLong(&net_message, SECURE_PROTOCOL);
        arg = COM_CheckParm("-testmodule");
        if (arg && arg < com_argc - 1) {
            _snprintf(info, sizeof(info) - 1, "\\%s\\%s", "private", com_argv[arg + 1]);
            info[sizeof(info) - 1] = 0;
            MSG_WriteString(&net_message, info);
        } else
            MSG_WriteByteInline(&net_message, 0);
        if (g_secure.cached)
            MSG_WriteBuf(&net_message, g_secure.cached->md5, 16);
        else
            for (int i = 0; i < 4; i++) MSG_WriteLong(&net_message, RandomLong(0, 0xFFFFFFF));
        break;
    case SECURE_NEXT:
        MSG_WriteString(&net_message, "NEXT");
        MSG_WriteLong(&net_message, g_secure.received);
        MSG_WriteByteInline(&net_message, 0);
        break;
    case SECURE_ABORT:
        MSG_WriteString(&net_message, "ABORT");
        MSG_WriteLong(&net_message, 0);
        g_secure.state = SECURE_FAILED;
        break;
    }
    NET_SendPacket(NS_SERVER, net_message.cursize, net_message.data, g_secureMasters->adr);
    net_message.flags &= ~2;
    net_message.cursize = 0;
    g_secure.lastrequest = Sys_FloatTime();
    g_secure.retries++;
}

/* 0B3200: Secure_DownloadFile - waits until the download is over; the data (or NULL if it was written to a file) */
byte *Secure_DownloadFile(const char *filename, int writeFile)
{
    if (!g_secureMasters) return NULL;
    g_secure.lastrequest = -9999;
    g_secure.state = SECURE_CHALLENGE;
    g_secure.challenge = 0;
    g_secureDelay = 0;
    g_secure.retries = 0;
    g_secure.size = 0;
    g_secure.received = 0;
    g_secure.buffer = NULL;
    g_secure.filename = filename;
    while (Secure_IsDownloading()) {
        while (NET_GetPacket(NS_SERVER))
            if (SameAddress(&net_from, &g_secureMasters->adr)) CL_Packet_N();
        Secure_SendRequest();
        Sleep_xb(1);
    }
    Secure_FinishDownload();
    if (writeFile && g_secure.buffer) {
        if (FS_Open(g_secure.filename, "wb"))           /* sic: this handle is never closed */
            COM_WriteFile(COM_SkipPath(g_secure.filename), g_secure.buffer, g_secure.size);
        free(g_secure.buffer);
        g_secure.buffer = NULL;
    }
    return g_secure.buffer;
}

/* 0B33A0: Secure_BeginDownload - the module arrives in result while the game goes on */
void Secure_BeginDownload(const char *filename, const securemodule_t *cached, securemodule_t *result)
{
    if (Secure_IsDownloading()) return;
    g_secure.lastrequest = -9999;
    g_secure.challenge = 0;
    g_secure.retries = 0;
    g_secureDelay = 1.0;
    g_secure.size = 0;
    g_secure.received = 0;
    g_secure.buffer = NULL;
    g_secure.state = SECURE_CHALLENGE;
    g_secure.filename = filename;
    g_secure.cached = cached;
    g_secure.result = result;
    Q_memset(result, 0, sizeof(securemodule_t));
}

/* 0B3440: Secure_DownloadModule */
int Secure_DownloadModule(const char *filename, securemodule_t *result)
{
    g_secure.cached = NULL;
    g_secure.result = result;
    result->data = Secure_DownloadFile(filename, 0);
    if (!result->data) return 0;
    result->size = g_secure.size;
    Q_memcpy(result->md5, g_secure.md5, 16);
    return 1;
}
