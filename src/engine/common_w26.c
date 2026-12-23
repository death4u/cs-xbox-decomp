/* common_w26.c - common.c leftovers (agent w26): path helpers, MSG coords / usercmds, hex helpers */
#include "w26.h"

/* 03EDF0: COM_SkipPath (edx = pathname: the part after the last / or \) */
char *COM_SkipPath(char *pathname)
{
    char *last = pathname;
    while (*pathname) {
        if (*pathname == '/' || *pathname == '\\')
            last = pathname + 1;
        pathname++;
    }
    return last;
}

/* 03EE10: COM_StripExtension (esi = in: copied backwards; the extension after the last path separator is cut) */
void COM_StripExtension(const char *in, char *out)
{
    const char *c = in + strlen(in);
    char *d = out + strlen(in);
    int stop = 0;
    while (c >= in) {
        if (!stop && *c == '.') {
            *d = 0;
            stop = 1;
        } else {
            if (*c == '/' || *c == '\\')
                stop = 1;
            *d = *c;
        }
        c--;
        d--;
    }
}

/* 03EE80: COM_FileExtension (eax = in: up to 7 characters after the first '.', in a static buffer) */
const char *COM_FileExtension(const char *in)
{
    int i;
    while (*in && *in != '.')
        in++;
    if (!*in)
        return "";
    in++;
    for (i = 0; i < 7 && *in; i++, in++)
        com_exten[i] = *in;
    com_exten[i] = 0;
    return com_exten;
}

/* 03EF20: COM_DefaultExtension (edx = path: appends extension when the file name has none) */
void COM_DefaultExtension(char *path, const char *extension)
{
    char *src = path + strlen(path) - 1;
    while (*src != '/' && src != path) {
        if (*src == '.')
            return;
        src--;
    }
    strncat(path, extension, 260 - strlen(src));   /* MAX_OSPATH - strlen(src): the original measures from src */
}

/* 03E6E0: MSG_ReadBitCoord (st0) */
float MSG_ReadBitCoord(void)
{
    float value = 0;
    int intval, fractval, signbit;
    intval = MSG_ReadOneBit();
    fractval = MSG_ReadOneBit();
    if (intval || fractval) {
        signbit = MSG_ReadOneBit();
        if (intval)
            intval = MSG_ReadBits(12);
        if (fractval)
            fractval = MSG_ReadBits(3);
        value = (float)(fractval * (1.0 / 8) + intval);
        if (signbit)
            value = -value;
    }
    return value;
}

/* 03E760: MSG_WriteBitCoord (the fraction is taken from the integer part, so it is always 0) */
void MSG_WriteBitCoord(float f)
{
    int signbit = f <= -0.125;
    int intval = Q_ftol(f);
    int fractval = intval * 8;
    intval = intval < 0 ? -intval : intval;
    fractval = (fractval < 0 ? -fractval : fractval) & 7;
    MSG_WriteOneBit(intval);
    MSG_WriteOneBit(fractval);
    if (intval || fractval) {
        MSG_WriteOneBit(signbit);
        if (intval)
            MSG_WriteBits(intval, 12);
        if (fractval)
            MSG_WriteBits(fractval, 3);
    }
}

/* 03E7F0: MSG_WriteBitVec3Coord */
void MSG_WriteBitVec3Coord(const float *fa)
{
    int xflag = fa[0] >= 0.125 || fa[0] <= -0.125;
    int yflag = fa[1] >= 0.125 || fa[1] <= -0.125;
    int zflag = fa[2] >= 0.125 || fa[2] <= -0.125;
    MSG_WriteOneBit(xflag);
    MSG_WriteOneBit(yflag);
    MSG_WriteOneBit(zflag);
    if (xflag)
        MSG_WriteBitCoord(fa[0]);
    if (yflag)
        MSG_WriteBitCoord(fa[1]);
    if (zflag)
        MSG_WriteBitCoord(fa[2]);
}

/* 03E080: MSG_WriteUsercmd (eax = buf) */
void MSG_WriteUsercmd(w8_sizebuf_t *buf, void *to, void *from)
{
    w26_delta_t **ppdesc = DELTA_LookupRegistration("usercmd_t");
    bfw.nCurOutputBit = 0;   /* MSG_StartBitWriting, inlined */
    bfw.pOutByte = buf->data + buf->cursize;
    bfw.pbuf = buf;
    DELTA_WriteDelta(from, to, 1, *ppdesc, 0);
    MSG_EndBitWriting(buf);
}

/* 03EC30: MSG_ReadUsercmd (edi = to) */
void MSG_ReadUsercmd(void *to, void *from)
{
    w26_delta_t *pdesc = SV_LookupDelta("usercmd_t");
    bfr.nBitFieldReadStartByte = msg_readcount;   /* MSG_StartBitReading(&net_message), inlined */
    bfr.pInByte = net_message.data + msg_readcount;
    bfr.nCurInputBit = 0;
    bfr.nBytesRead = 0;
    bfr.pbuf = &net_message;
    bfr.nMsgReadCount = msg_readcount + 1;
    if (msg_readcount + 1 > net_message.cursize)
        msg_badread = 1;
    DELTA_ParseDelta(from, to, pdesc);
    if (bfr.nMsgReadCount > net_message.cursize)   /* MSG_EndBitReading, inlined */
        msg_badread = 1;
    msg_readcount = bfr.nMsgReadCount;
    bfr.nBitFieldReadStartByte = 0;
    bfr.nCurInputBit = 0;
    bfr.nBytesRead = 0;
    bfr.pInByte = 0;
    bfr.pbuf = 0;
    NormalizeAngles((float *)((byte *)to + 4));   /* to->viewangles */
}
