/* common_w20.c - the bit reader of the engine's common.c (agent w20).  The reader state is GoldSrc's bf_read
 * (bfread at 42FFF8); the words are read unaligned and little-endian, as the x86 original does. */
#include "w20.h"

/* 03E480: MSG_StartBitReading (eax = msg) */
void MSG_StartBitReading(w8_sizebuf_t *msg)
{
    bfr.nMsgReadCount = msg_readcount;
    bfr.nBitFieldReadStartByte = msg_readcount;
    bfr.nCurInputBit = 0;
    bfr.nBytesRead = 0;
    bfr.pInByte = msg->data + msg_readcount;
    bfr.pbuf = msg;
    bfr.nMsgReadCount = msg_readcount + 1;
    if (bfr.nMsgReadCount > msg->cursize) msg_badread = 1;
}

/* 03E4D0: MSG_ReadOneBit */
int MSG_ReadOneBit(void)
{
    int nValue;
    if (msg_badread) return 1;
    if (bfr.nCurInputBit >= 8) {
        bfr.nMsgReadCount++;
        bfr.nCurInputBit = 0;
        bfr.nBytesRead++;
        bfr.pInByte++;
    }
    if (bfr.nMsgReadCount > bfr.pbuf->cursize) {
        msg_badread = 1;
        return 1;
    }
    nValue = (*bfr.pInByte & BITTABLE[bfr.nCurInputBit]) != 0;
    bfr.nCurInputBit++;
    return nValue;
}

static inline unsigned int rd32_w20(const byte *p)   /* unaligned little-endian load */
{
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((unsigned int)p[3] << 24);
}

/* 03E560: MSG_ReadBits (eax = numbits, up to 32) */
unsigned int MSG_ReadBits(int numbits)
{
    unsigned int result;
    int nbits;
    if (msg_badread) return 1;
    if (bfr.nCurInputBit >= 8) {
        bfr.nMsgReadCount++;
        bfr.nBytesRead++;
        bfr.pInByte++;
        bfr.nCurInputBit = 0;
    }
    nbits = bfr.nCurInputBit + numbits;
    if ((unsigned int)nbits > 32) {
        result = rd32_w20(bfr.pInByte) >> bfr.nCurInputBit;
        bfr.pInByte += 4;
        result |= (ROWBITTABLE[nbits & 7] & rd32_w20(bfr.pInByte)) << (32 - bfr.nCurInputBit);
        bfr.nCurInputBit = nbits & 7;
        bfr.nMsgReadCount += 4;
        bfr.nBytesRead += 4;
    } else {
        int n = (unsigned int)nbits >> 3;
        result = ROWBITTABLE[numbits] & (rd32_w20(bfr.pInByte) >> bfr.nCurInputBit);
        if (nbits & 7) bfr.nCurInputBit = nbits & 7;
        else {
            bfr.nCurInputBit = 8;
            n--;
        }
        bfr.pInByte += n;
        bfr.nMsgReadCount += n;
        bfr.nBytesRead += n;
    }
    if (bfr.nMsgReadCount > bfr.pbuf->cursize) {
        msg_badread = 1;
        result = 1;
    }
    return result;
}

/* 03E670: MSG_PeekBits (MSG_ReadBits, then the reader state back; msg_badread stays) */
unsigned int MSG_PeekBits(int numbits)
{
    w20_bfread_t save = bfr;
    unsigned int r = MSG_ReadBits(numbits);
    bfr = save;
    return r;
}

/* 03E8C0: MSG_ReadCoord (st0: a short in 1/8 units) */
xreal MSG_ReadCoord(void)
{
    int i;
    if (msg_readcount + 2 > net_message.cursize) {
        i = -1;
        msg_badread = 1;
        return i * (xreal)0.125;
    }
    i = (short)(net_message.data[msg_readcount] + net_message.data[msg_readcount + 1] * 256);
    msg_readcount += 2;
    return i * (xreal)0.125;
}

/* 03E920: MSG_ReadByte */
int MSG_ReadByte(void)
{
    int c;
    if (msg_readcount + 1 > net_message.cursize) {
        msg_badread = 1;
        return -1;
    }
    c = net_message.data[msg_readcount];
    msg_readcount++;
    return c;
}

/* 03E960: MSG_ReadShort */
int MSG_ReadShort(void)
{
    int c;
    if (msg_readcount + 2 > net_message.cursize) {
        msg_badread = 1;
        return -1;
    }
    c = (short)(net_message.data[msg_readcount] + (net_message.data[msg_readcount + 1] << 8));
    msg_readcount += 2;
    return c;
}

/* 03E9B0: MSG_ReadWord */
int MSG_ReadWord(void)
{
    int c;
    if (msg_readcount + 2 > net_message.cursize) {
        msg_badread = 1;
        return -1;
    }
    c = (unsigned short)(net_message.data[msg_readcount] + (net_message.data[msg_readcount + 1] << 8));
    msg_readcount += 2;
    return c;
}

/* 03E9F0: MSG_ReadLong */
int MSG_ReadLong(void)
{
    int c;
    if (msg_readcount + 4 > net_message.cursize) {
        msg_badread = 1;
        return -1;
    }
    c = net_message.data[msg_readcount] + (net_message.data[msg_readcount + 1] << 8)
        + (net_message.data[msg_readcount + 2] << 16) + (net_message.data[msg_readcount + 3] << 24);
    msg_readcount += 4;
    return c;
}

/* 03EA50: MSG_ReadBuf (edx = iSize) */
int MSG_ReadBuf(int iSize, void *pbuf)
{
    if (msg_readcount + iSize > net_message.cursize) {
        msg_badread = 1;
        return -1;
    }
    Q_memcpy(pbuf, net_message.data + msg_readcount, iSize);
    msg_readcount += iSize;
    return 1;
}

/* 03EA90: MSG_ReadString (up to 8191 characters, into a static buffer) */
char *MSG_ReadString(void)
{
    unsigned int l = 0;
    int c;
    for (;;) {
        if (msg_readcount + 1 > net_message.cursize) {
            msg_badread = 1;
            break;
        }
        c = (signed char)net_message.data[msg_readcount];
        msg_readcount++;
        if (c == -1 || c == 0) break;
        msg_string[l++] = c;
        if (l >= 0x1FFF) break;
    }
    msg_string[l] = 0;
    return msg_string;
}

/* 03EB10: MSG_ReadStringLine (up to a newline; 2047 characters) */
char *MSG_ReadStringLine(void)
{
    unsigned int l = 0;
    int c;
    for (;;) {
        if (msg_readcount + 1 > net_message.cursize) {
            msg_badread = 1;
            break;
        }
        c = (signed char)net_message.data[msg_readcount];
        msg_readcount++;
        if (c == -1 || c == 0 || c == '\n') break;
        msg_stringline[l++] = c;
        if (l >= 0x7FF) break;
    }
    msg_stringline[l] = 0;
    return msg_stringline;
}

/* 03EB80: MSG_ReadAngle (st0: a signed byte, 360/256 degrees) */
xreal MSG_ReadAngle(void)
{
    int c;
    if (msg_readcount + 1 > net_message.cursize) {
        c = -1;
        msg_badread = 1;
        return c * (xreal)1.40625;
    }
    c = (signed char)net_message.data[msg_readcount];
    msg_readcount++;
    return c * (xreal)1.40625;
}

/* 03EBD0: MSG_ReadHiresAngle (st0: a short, 360/65536 degrees) */
xreal MSG_ReadHiresAngle(void)
{
    int i;
    if (msg_readcount + 2 > net_message.cursize) {
        i = -1;
        msg_badread = 1;
        return i * (xreal)0.0054931640625;
    }
    i = (short)(net_message.data[msg_readcount] + net_message.data[msg_readcount + 1] * 256);
    msg_readcount += 2;
    return i * (xreal)0.0054931640625;
}

/* 03ECE0: SZ_GetSpace */
void *SZ_GetSpace(w8_sizebuf_t *buf, int length)
{
    void *data;
    const char *name;
    if (buf->cursize + length > buf->maxsize) {
        if (!(buf->flags & FSB_ALLOWOVERFLOW)) {
            name = buf->buffername ? buf->buffername : "???";
            if (!buf->maxsize) Sys_Error("SZ_GetSpace:  Tried to write to an uninitialized sizebuf_t: %s", name);
            else Sys_Error("SZ_GetSpace: overflow without FSB_ALLOWOVERFLOW set on %s", name);
        }
        if (length > buf->maxsize && !(buf->flags & FSB_ALLOWOVERFLOW))
            Sys_Error("SZ_GetSpace: %i is > full buffer size on %s", length, buf->buffername ? buf->buffername : "???");
        Con_Printf("SZ_GetSpace: overflow on %s\n", buf->buffername ? buf->buffername : "???");
        buf->flags |= FSB_OVERFLOWED;
        buf->cursize = 0;
    }
    data = buf->data + buf->cursize;
    buf->cursize += length;
    return data;
}

/* 03ED90: SZ_Print (ecx = buf, edi = data: appends, writing over a trailing 0) */
void SZ_Print(w8_sizebuf_t *buf, const char *data)
{
    int len = 0;
    while (data[len]) len++;
    len++;
    if (buf->data[buf->cursize - 1])
        Q_memcpy(SZ_GetSpace(buf, len), data, len);
    else
        Q_memcpy((byte *)SZ_GetSpace(buf, len - 1) - 1, data, len);
}

/* 03E000: MSG_WriteLong (eax = sb, ecx = c) */
void MSG_WriteLong(w8_sizebuf_t *sb, int c)
{
    byte *buf = SZ_GetSpace(sb, 4);
    buf[0] = c;
    buf[3] = c >> 24;
    buf[1] = c >> 8;
    buf[2] = c >> 16;
}

/* 03E030: MSG_WriteString (ecx = sb, esi = s; NULL writes "") */
void MSG_WriteString(w8_sizebuf_t *sb, const char *s)
{
    int l = 0;
    if (!s) {
        Q_memcpy(SZ_GetSpace(sb, 1), "", 1);
        return;
    }
    while (s[l]) l++;
    Q_memcpy(SZ_GetSpace(sb, l + 1), s, l + 1);
}

static inline void wr32_w20(byte *p, unsigned int v)
{
    p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24;
}

/* 03E160: MSG_WriteOneBit */
void MSG_WriteOneBit(int nValue)
{
    if (bfw.nCurOutputBit >= 8) {
        SZ_GetSpace(bfw.pbuf, 1);
        bfw.nCurOutputBit = 0;
        bfw.pOutByte++;
    }
    if (bfw.pbuf->flags & FSB_OVERFLOWED) return;
    if (nValue) *bfw.pOutByte |= (byte)BITTABLE[bfw.nCurOutputBit];
    else *bfw.pOutByte &= (byte)INVBITTABLE[bfw.nCurOutputBit];
    bfw.nCurOutputBit++;
}

/* 03E1D0: MSG_EndBitWriting (clears the unused bits of the last byte and takes it) */
void MSG_EndBitWriting(w8_sizebuf_t *msg)
{
    if (bfw.pbuf->flags & FSB_OVERFLOWED) return;
    *bfw.pOutByte &= 0xFF >> (8 - bfw.nCurOutputBit);
    SZ_GetSpace(bfw.pbuf, 1);
    bfw.nCurOutputBit = 0;
    bfw.pOutByte = 0;
    bfw.pbuf = 0;
}

/* 03E220: MSG_WriteBits (eax = data, ecx = numbits, up to 32; too large values are saturated) */
void MSG_WriteBits(unsigned int data, int numbits)
{
    int nBytes = 0, nBitsLeft, cur;
    if (numbits < 32 && data >= (1u << numbits)) data = ROWBITTABLE[numbits];
    if (bfw.nCurOutputBit >= 8) {
        nBytes = 1;
        bfw.nCurOutputBit = 0;
        bfw.pOutByte++;
    }
    nBitsLeft = bfw.nCurOutputBit + numbits;
    if ((unsigned int)nBitsLeft > 32) {
        SZ_GetSpace(bfw.pbuf, nBytes + 4);
        cur = bfw.nCurOutputBit;
        wr32_w20(bfw.pOutByte, (rd32_w20(bfw.pOutByte) & ROWBITTABLE[cur]) | (data << cur));
        bfw.nCurOutputBit = nBitsLeft & 7;
        bfw.pOutByte += 4;
        wr32_w20(bfw.pOutByte, 0);
        wr32_w20(bfw.pOutByte, rd32_w20(bfw.pOutByte) | (data >> (32 - cur)));
    } else {
        int n = (unsigned int)nBitsLeft >> 3, rem = nBitsLeft & 7;
        if (!rem) n--;
        SZ_GetSpace(bfw.pbuf, nBytes + n);
        cur = bfw.nCurOutputBit;
        wr32_w20(bfw.pOutByte, (rd32_w20(bfw.pOutByte) & ROWBITTABLE[cur]) | (data << cur));
        bfw.nCurOutputBit = rem ? rem : 8;
        bfw.pOutByte += n;
    }
}

/* 03E350: MSG_WriteSBits (eax = data, edi = numbits: a sign bit and numbits - 1 bits of magnitude) */
void MSG_WriteSBits(int data, int numbits)
{
    if (numbits < 32) {
        int maxnum = (1 << (numbits - 1)) - 1;
        if (data > maxnum) data = maxnum;
        else if (data < -maxnum) data = -maxnum;
    }
    MSG_WriteOneBit(data < 0);
    MSG_WriteBits(data < 0 ? -data : data, numbits - 1);
}

/* 03E420: MSG_WriteBitAngle (edi = numbits) */
void MSG_WriteBitAngle(float fAngle, int numbits)
{
    unsigned int shift;
    int d;
    if (numbits >= 32) {
        Sys_Error("Can't write bit angle with 32 bits precision\n");
        return;
    }
    shift = 1u << numbits;
    d = Q_ftol((xreal)shift * fAngle) / 360;
    MSG_WriteBits(d & (shift - 1), numbits);
}

/* 03EF80: eng_COM_Parse (COM_Parse of the engine; the game DLL has its own COM_Parse, 149F10) (eax = data: the next token into com_token; NULL at the end) */
char *eng_COM_Parse(char *data)
{
    int c, len = 0;
    if (s_com_token_unget) {
        s_com_token_unget = 0;
        return data;
    }
    com_token[0] = 0;
    if (!data) return 0;
skipwhite:
    while ((c = *data) <= ' ') {
        if (!c) return 0;
        data++;
    }
    if (c == '/' && data[1] == '/') {   /* // comment: to the end of the line */
        while (*data && *data != '\n') data++;
        goto skipwhite;
    }
    if (c == '"') {   /* quoted string */
        data++;
        for (;;) {
            c = *data++;
            if (c == '"' || !c || len >= 0x3FF) {
                com_token[len] = 0;
                return data;
            }
            com_token[len++] = c;
        }
    }
    if (c == '{' || c == '}' || c == ')' || c == '(' || c == '\'' || (!com_ignorecolons && c == ':') || c == ',') {
        com_token[0] = c;
        com_token[1] = 0;
        return data + 1;
    }
    do {   /* a word */
        data++;
        com_token[len++] = c;
        c = *data;
        if (c == '{' || c == '}' || c == ')' || c == '(' || c == '\'' || (!com_ignorecolons && c == ':') || c == ',') break;
    } while (len < 0x3FF && c > ' ');
    com_token[len] = 0;
    return data;
}

/* 03F0A0: COM_ParseLine (eax = data: the rest of the line into com_token) */
char *COM_ParseLine(char *data)
{
    int c, len = 0;
    if (s_com_token_unget) {
        s_com_token_unget = 0;
        return data;
    }
    com_token[0] = 0;
    if (!data) return 0;
    c = *data;
    do {
        com_token[len] = c;
        c = *++data;
        len++;
    } while (c >= ' ' && len < 0x3FF);
    com_token[len] = 0;
    if (!c) return 0;
    while ((c = *data) < ' ') {
        if (!c) return 0;
        data++;
    }
    return data;
}

/* 03F110: COM_TokenWaiting (eax = buffer: anything but blanks before the end of the line?) */
int COM_TokenWaiting(char *buffer)
{
    char *p;
    for (p = buffer; *p && *p != '\n'; p++)
        if (!isspace(*p) || isalnum(*p)) return 1;
    return 0;
}

/* 03F1B0: COM_InitArgv (eax = argv: com_cmdline, com_argc/com_argv; -safe appends the safe-mode switches) */
void COM_InitArgv(char **argv, int argc)
{
    int i, j = 0, n = 0, safe = 0;
    while (j < argc && n < 0xFF) {
        for (i = 0; argv[j][i]; i++) {
            com_cmdline[n++] = argv[j][i];
            if (n >= 0xFF) goto done;
        }
        if (n >= 0xFF) break;
        com_cmdline[n++] = ' ';
        if (++j >= 100) break;
    }
done:
    com_cmdline[n] = 0;
    for (com_argc = 0; com_argc < argc && com_argc < 100; com_argc++) {
        const char *a = argv[com_argc], *b = "-safe";
        largv[com_argc] = argv[com_argc];
        while (*a == *b && *a) a++, b++;
        if (*a == *b) safe = 1;
    }
    com_argv = largv;
    if (safe) {
        for (i = 0; i < 7; i++) largv[com_argc++] = safeargvs[i];
    }
    largv[com_argc] = argvdummy;
}

/* 03DA50: Q_memset (edx = dest, eax = fill, ecx = count) */
void Q_memset(void *dest, int fill, int count)
{
    int i;
    if ((((int)dest | count) & 3) == 0) {
        unsigned int f = fill | (fill << 8) | (fill << 16) | ((unsigned int)fill << 24);
        count >>= 2;
        for (i = 0; i < count; i++) ((unsigned int *)dest)[i] = f;
    } else
        for (i = 0; i < count; i++) ((byte *)dest)[i] = fill;
}

/* 03DAA0: Q_memcpy (eax = dest, ecx = src, edx = count; forward, by dwords when all three are aligned) */
void Q_memcpy(void *dest, const void *src, int count)
{
    int i;
    if ((((int)dest | (int)src | count) & 3) == 0) {
        count >>= 2;
        for (i = 0; i < count; i++) ((int *)dest)[i] = ((const int *)src)[i];
    } else
        for (i = 0; i < count; i++) ((byte *)dest)[i] = ((const byte *)src)[i];
}

/* 03DAF0: Q_memcmp (edx = m1, ecx = count: compared from the end; -1 or 0) */
int Q_memcmp(const void *m1, const void *m2, int count)
{
    while (count) {
        count--;
        if (((const byte *)m1)[count] != ((const byte *)m2)[count]) return -1;
    }
    return 0;
}

/* 03DB20: Q_strcpy (ecx = dest, edx = src) */
void Q_strcpy(char *dest, const char *src)
{
    while (*src) *dest++ = *src++;
    *dest = 0;
}

/* 03DB40: Q_strncpy (edx = dest, ecx = src, eax = count; terminated only when there is room) */
void Q_strncpy(char *dest, const char *src, int count)
{
    while (*src && count--) *dest++ = *src++;
    if (count > 0) *dest = 0;
}

/* 03DB70: Q_strlen (ecx = str) */
int Q_strlen(const char *str)
{
    int count = 0;
    while (str[count]) count++;
    return count;
}

static inline int Q_strlen_inl_w20(const char *s) { int n = 0; while (s[n]) n++; return n; }

/* 03DB90: Q_strcat (ecx = dest, edx = src) */
void Q_strcat(char *dest, const char *src)
{
    dest += Q_strlen_inl_w20(dest);
    while (*src) *dest++ = *src++;
    *dest = 0;
}

/* 03DBD0: Q_strcmp (ecx, edx: -1 or 0) */
int Q_strcmp(const char *s1, const char *s2)
{
    while (*s1 == *s2) {
        if (!*s1) return 0;
        s1++; s2++;
    }
    return -1;
}

/* 03DC00: Q_strncmp (eax = s1, edx = s2, ecx = count: -1 or 0) */
int Q_strncmp(const char *s1, const char *s2, int count)
{
    while (count) {
        count--;
        if (*s1 != *s2) return -1;
        if (!*s1) return 0;
        s1++; s2++;
    }
    return 0;
}
