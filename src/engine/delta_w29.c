/* delta_w29.c - delta.c (agent w29): marking the changed fields, writing and parsing deltas, the registry lookup.
 * (DELTA_AddDefinition and DELTA_Init: w20 / w14.) */
#include "delta_w29.h"

#define FIELD(p, d) ((byte *)(p) + (d)->fieldOffset)

/* 044200: DELTA_CountSendFields (edx = pFields) - counts the marked fields (and their send statistics) */
int DELTA_CountSendFields(delta_t *pFields)
{
    int i, c = 0;
    delta_description_t *d;
    for (i = 0; i < pFields->fieldCount; i++) {
        d = &pFields->pdd[i];
        if (d->flags & FDT_MARK) {
            d->stats.sendcount++;
            c++;
        }
    }
    return c;
}

/* 044230: DELTA_MarkSendFields - marks the fields that differ between from and to, then the conditional encoder */
void DELTA_MarkSendFields(byte *from, byte *to, delta_t *pFields)
{
    int i, n = pFields->fieldCount;
    delta_description_t *d;
    for (i = 0; i < n; i++) {
        d = &pFields->pdd[i];
        switch (d->fieldType & ~DT_SIGNED) {
        case DT_FLOAT:
        case DT_INTEGER:
        case DT_ANGLE:
            if (*(int *)FIELD(from, d) != *(int *)FIELD(to, d))
                d->flags |= FDT_MARK;
            break;
        case DT_BYTE:
            if (*FIELD(from, d) != *FIELD(to, d))
                d->flags |= FDT_MARK;
            break;
        case DT_SHORT:
            if (*(short *)FIELD(from, d) != *(short *)FIELD(to, d))
                d->flags |= FDT_MARK;
            break;
        case DT_TIMEWINDOW_8:
            if (Q_ftol(*(ufloat *)FIELD(from, d) * 100.0) != Q_ftol(*(ufloat *)FIELD(to, d) * 100.0))
                d->flags |= FDT_MARK;
            break;
        case DT_TIMEWINDOW_BIG:
            if (Q_ftol(*(ufloat *)FIELD(from, d) * 1000.0) != Q_ftol(*(ufloat *)FIELD(to, d) * 1000.0))
                d->flags |= FDT_MARK;
            break;
        case DT_STRING: {   /* Q_stricmp */
            const char *s1 = (const char *)FIELD(from, d), *s2 = (const char *)FIELD(to, d);
            int differ = 0, c2;
            while (*s1) {
                if (!*s2) {
                    differ = 1;
                    break;
                }
                c2 = tolower(*s2);
                if (tolower(*s1) != c2) {
                    differ = 1;
                    break;
                }
                s1++;
                s2++;
            }
            if (differ || *s2)
                d->flags |= FDT_MARK;
            break;
        }
        default:
            Con_Printf("Bad field type %i\n", d->fieldType & ~DT_SIGNED);
            break;
        }
    }
    if (pFields->conditionalencode)
        pFields->conditionalencode(pFields, from, to);
}

/* 0444B0: DELTA_SetSendFlagBits (ebx = bits) - the marked fields as a bit mask, and its length in bytes */
void DELTA_SetSendFlagBits(delta_t *pFields, int *bits, int *bytecount)
{
    int i, lastbit = -1;
    bits[0] = 0;
    bits[1] = 0;
    for (i = pFields->fieldCount - 1; i >= 0; i--) {
        if (pFields->pdd[i].flags & FDT_MARK) {
            if (lastbit == -1)
                lastbit = i;
            bits[i > 31] |= 1 << (i & 31);
        }
    }
    *bytecount = (lastbit >> 3) + 1;
}

/* 044530: DELTA_WriteMarkedFields - the marked fields of to into the bit stream */
void DELTA_WriteMarkedFields(byte *to, delta_t *pFields)
{
    int i, n = pFields->fieldCount, sign, v;
    delta_description_t *d;
    for (i = 0; i < n; i++) {
        d = &pFields->pdd[i];
        if (!(d->flags & FDT_MARK))
            continue;
        sign = d->fieldType & DT_SIGNED;
        switch (d->fieldType & ~DT_SIGNED) {
        case DT_FLOAT:
            v = DELTA_FTOL(*(ufloat *)FIELD(to, d) * (xreal)d->premultiply);
            if (sign)
                MSG_WriteSBits(v, d->significant_bits);
            else
                MSG_WriteBits(v, d->significant_bits);
            break;
        case DT_ANGLE:
            MSG_WriteBitAngle(*(ufloat *)FIELD(to, d), d->significant_bits);
            break;
        case DT_TIMEWINDOW_8:
            v = Q_ftol(*(ufloat *)FIELD(to, d) * (xreal)100.0f);
            MSG_WriteSBits(Q_ftol(sv_time * 100.0) - v, 8);
            break;
        case DT_TIMEWINDOW_BIG:
            v = Q_ftol(*(ufloat *)FIELD(to, d) * (xreal)d->premultiply);
            MSG_WriteSBits(Q_ftol(d->premultiply * (xreal)sv_time) - v, d->significant_bits);
            break;
        case DT_BYTE:
            if (sign)
                MSG_WriteSBits((signed char)Q_ftol((xreal)*(signed char *)FIELD(to, d) * d->premultiply), d->significant_bits);
            else
                MSG_WriteBits((byte)Q_ftol((xreal)*FIELD(to, d) * d->premultiply), d->significant_bits);
            break;
        case DT_SHORT:
            if (sign)
                MSG_WriteSBits((short)Q_ftol((xreal)*(short *)FIELD(to, d) * d->premultiply), d->significant_bits);
            else
                MSG_WriteBits((unsigned short)Q_ftol((xreal)*(unsigned short *)FIELD(to, d) * d->premultiply), d->significant_bits);
            break;
        case DT_INTEGER:
            if (sign)
                MSG_WriteSBits(DELTA_FTOL((xreal)*(int *)FIELD(to, d) * d->premultiply), d->significant_bits);
            else
                MSG_WriteBits(DELTA_FTOL((xreal)*(unsigned int *)FIELD(to, d) * d->premultiply), d->significant_bits);
            break;
        case DT_STRING: {   /* MSG_WriteBitString */
            const char *s = (const char *)FIELD(to, d);
            if (s)
                for (; *s; s++)
                    MSG_WriteBits(*s, 8);
            MSG_WriteBits(0, 8);
            break;
        }
        default:
            Con_Printf("unknown send field type\n");
            break;
        }
    }
}

/* 044800: DELTA_CheckDelta (esi = pFields) - the number of fields that differ */
int DELTA_CheckDelta(byte *from, byte *to, delta_t *pFields)
{
    int i;
    for (i = 0; i < pFields->fieldCount; i++)   /* DELTA_ClearFlags */
        pFields->pdd[i].flags = 0;
    DELTA_MarkSendFields(from, to, pFields);
    return DELTA_CountSendFields(pFields);
}

/* 044840: DELTA_WriteDelta (esi = pFields, eax = callback) - the changed fields (all marked ones, or a header with
 * none when forced); callback runs before the header */
int DELTA_WriteDelta(byte *from, byte *to, int force, delta_t *pFields, void (*callback)(void))
{
    int i, bytecount, bits[2];
    for (i = 0; i < pFields->fieldCount; i++)   /* DELTA_ClearFlags */
        pFields->pdd[i].flags = 0;
    DELTA_MarkSendFields(from, to, pFields);
    if (DELTA_CountSendFields(pFields) || force) {
        DELTA_SetSendFlagBits(pFields, bits, &bytecount);
        if (callback)
            callback();
        MSG_WriteBits(bytecount, 3);
        for (i = 0; i < bytecount; i++)
            MSG_WriteBits(((byte *)bits)[i], 8);
        DELTA_WriteMarkedFields(to, pFields);
    }
    return 1;
}

static int delta_bitpos(void)
{
    if (bfread.pbuf)
        return bfread.nCurInputBit + 8 * bfread.nBytesRead;
    return 8 * msg_readcount;
}

/* 0448F0: DELTA_ParseDelta - reads a delta against from into to; returns the number of bits read */
int DELTA_ParseDelta(byte *from, byte *to, delta_t *pFields)
{
    int start = delta_bitpos(), bits[2], i, c, n, sign, v, t;
    byte *p, *q;
    delta_description_t *d;
    bits[0] = 0;
    bits[1] = 0;
    c = MSG_ReadBits(3);
    for (i = 0; i < c; i++)
        ((byte *)bits)[i] = (byte)MSG_ReadBits(8);
    n = pFields->fieldCount;
    for (i = 0; i < n; i++) {
        d = &pFields->pdd[i];
        if (!(bits[i > 31] & (1 << (i & 31)))) {   /* unchanged: copy */
            switch (d->fieldType & ~DT_SIGNED) {
            case DT_FLOAT:
            case DT_INTEGER:
            case DT_ANGLE:
            case DT_TIMEWINDOW_8:
            case DT_TIMEWINDOW_BIG:
                *(int *)FIELD(to, d) = *(int *)FIELD(from, d);
                break;
            case DT_BYTE:
                *FIELD(to, d) = *FIELD(from, d);
                break;
            case DT_SHORT:
                *(short *)FIELD(to, d) = *(short *)FIELD(from, d);
                break;
            case DT_STRING: {   /* (the terminator is not copied unless the string is empty) */
                byte ch;
                p = FIELD(from, d);
                q = FIELD(to, d);
                ch = *p;
                do {
                    *q++ = ch;
                    ch = *++p;
                } while (ch);
                break;
            }
            default:
                Con_Printf("unparseable field type %i\n", d->fieldType & ~DT_SIGNED);
                break;
            }
            continue;
        }
        d->stats.receivedcount++;
        sign = d->fieldType & DT_SIGNED;
        switch (d->fieldType & ~DT_SIGNED) {
        case DT_FLOAT:
            if (sign) {
                int s = MSG_ReadOneBit();
                v = MSG_ReadBits(d->significant_bits - 1);
                if (s)
                    v = -v;
                *(ufloat *)FIELD(to, d) = (float)((xreal)v / d->premultiply * d->postmultiply);
            } else {
                v = MSG_ReadBits(d->significant_bits);
                *(ufloat *)FIELD(to, d) = (float)((xreal)(unsigned int)v / d->premultiply * d->postmultiply);
            }
            break;
        case DT_ANGLE:
            v = MSG_ReadBits(d->significant_bits);
            *(ufloat *)FIELD(to, d) = (float)((xreal)360.0 / (xreal)(1 << (d->significant_bits & 31)) * (xreal)(unsigned int)v);
            break;
        case DT_TIMEWINDOW_8: {
            int s = MSG_ReadOneBit();
            v = MSG_ReadBits(7);
            if (s)
                v = -v;
            t = Q_ftol(cl_mtime0 * 100.0);
            *(ufloat *)FIELD(to, d) = (float)(((xreal)t - v) * (xreal)0.01f);
            break;
        }
        case DT_TIMEWINDOW_BIG: {
            int s = MSG_ReadOneBit();
            v = MSG_ReadBits(d->significant_bits - 1);
            if (s)
                v = -v;
            *(ufloat *)FIELD(to, d) = (float)(((xreal)d->premultiply * cl_mtime0 - v) / d->premultiply);
            break;
        }
        case DT_BYTE:
            if (sign) {
                int s = MSG_ReadOneBit();
                v = MSG_ReadBits(d->significant_bits - 1);
                if (s)
                    v = -v;
                v = (signed char)Q_ftol((xreal)(signed char)v / d->premultiply);
                *FIELD(to, d) = (byte)Q_ftol((xreal)v * d->postmultiply);
            } else {
                v = (byte)MSG_ReadBits(d->significant_bits);
                v = (byte)Q_ftol((xreal)v / d->premultiply);
                *FIELD(to, d) = (byte)Q_ftol((xreal)v * d->postmultiply);
            }
            break;
        case DT_SHORT:
            if (sign) {
                int s = MSG_ReadOneBit();
                v = MSG_ReadBits(d->significant_bits - 1);
                if (s)
                    v = -v;
                v = (short)Q_ftol((xreal)(short)v / d->premultiply);
                *(short *)FIELD(to, d) = (short)Q_ftol((xreal)v * d->postmultiply);
            } else {
                v = (unsigned short)MSG_ReadBits(d->significant_bits);
                v = (unsigned short)Q_ftol((xreal)v / d->premultiply);
                *(short *)FIELD(to, d) = (short)Q_ftol((xreal)v * d->postmultiply);
            }
            break;
        case DT_INTEGER:
            if (sign) {   /* (the original converts as unsigned here) */
                int s = MSG_ReadOneBit();
                v = MSG_ReadBits(d->significant_bits - 1);
                if (s)
                    v = -v;
                v = DELTA_FTOL((xreal)(unsigned int)v / d->premultiply);
                *(int *)FIELD(to, d) = DELTA_FTOL((xreal)(unsigned int)v * d->postmultiply);
            } else {      /* (and as signed here) */
                v = MSG_ReadBits(d->significant_bits);
                v = DELTA_FTOL((xreal)v / d->premultiply);
                *(int *)FIELD(to, d) = DELTA_FTOL((xreal)v * d->postmultiply);
            }
            break;
        case DT_STRING:
            q = FIELD(to, d);
            do
                *q = (byte)MSG_ReadBits(8);
            while (*q++);
            break;
        default:
            Con_Printf("unparseable field type %i\n", d->fieldType & ~DT_SIGNED);
            break;
        }
    }
    return delta_bitpos() - start;
}

/* 046070: DELTA_LookupRegistration (ecx = name) - the registered description of a type (case-insensitive) */
delta_t **DELTA_LookupRegistration(const char *name)
{
    delta_registry_t *p;
    for (p = g_deltaregistry; p; p = p->next) {
        const char *s1 = p->name, *s2 = name;
        int n = 99999, c1, c2;
        for (;;) {   /* Q_strncasecmp(p->name, name, 99999) == 0 */
            c1 = *s1++;
            c2 = *s2++;
            n--;
            if (c1 != c2) {
                if (c1 >= 'a' && c1 <= 'z')
                    c1 -= 'a' - 'A';
                if (c2 >= 'a' && c2 <= 'z')
                    c2 -= 'a' - 'A';
                if (c1 != c2)
                    break;
            }
            if (!c1 || !n)
                return &p->pdesc;
        }
    }
    return 0;
}
