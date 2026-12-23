/* vgui_stream_c2.c - vgui::FileInputStream, DataInputStream and the TGA loader (decompiled from default.xbe) */
#include "vgui_c2.h"
int fseek(void *file, long offset, int origin); int fclose(void *file); unsigned fread(void *buffer, unsigned size, unsigned count, void *file);

/* 108C50: FileInputStream_seekStart */
void FileInputStream_seekStart(FileInputStream *self, byte *success) { *success = self->_fp ? fseek(self->_fp, 0, 0) != 0 : FALSE; }     /* sic: != 0 */

/* 108C80: FileInputStream_seekRelative */
void FileInputStream_seekRelative(FileInputStream *self, int count, byte *success) { *success = self->_fp ? fseek(self->_fp, 1, count) != 0 : FALSE; }     /* sic: the arguments are exchanged */

/* 108CB0: FileInputStream_seekEnd */
void FileInputStream_seekEnd(FileInputStream *self, byte *success) { *success = self->_fp ? fseek(self->_fp, 2, 0) != 0 : FALSE; }     /* sic */

/* 108CE0: FileInputStream_getAvailable */
int FileInputStream_getAvailable(FileInputStream *self, byte *success)
{
    *success = FALSE;
    return 0;
}

/* 108D00: FileInputStream_readUChar */
byte FileInputStream_readUChar(FileInputStream *self, byte *success)
{
    byte value;
    if (!self->_fp) {
        *success = FALSE;
        return 0;
    }
    *success = fread(&value, 1, 1, self->_fp) == 1;
    return value;
}

/* 108D40: FileInputStream_readUChars */
void FileInputStream_readUChars(FileInputStream *self, byte *buf, int count, byte *success) { *success = self->_fp ? fread(buf, count, 1, self->_fp) == 1 : FALSE; }

/* 108D80: FileInputStream_close_Checked */
void FileInputStream_close_Checked(FileInputStream *self, byte *success) { *success = self->_fp ? fclose(self->_fp) == 0 : FALSE; }

/* 108DB0: FileInputStream_closeQuietly */
void FileInputStream_closeQuietly(FileInputStream *self)
{
    byte success;
    V_InputStream_close(self, &success);
}

/* DataInputStream reads numbers from another stream.  In C++ InputStream is a virtual base class of it: its methods get a pointer to
 * that part of the object, and callers through the base's vtable go over the "adjustor" functions. */
typedef struct {
    void **vtbl;
    const int *vbtable;             /* [1]: the offset of the base part from here */
    InputStream *_is;
    int vtordisp;                   /* 0 after the constructor */
    void **base_vtbl;
} DataInputStream;
GLOBAL(void *, DataInputStream_vtbl[]);          /* 3446D0 */
GLOBAL(void *, DataInputStream_base_vtbl[]);     /* 3446B0 */
GLOBAL(int, DataInputStream_vbtable[]);          /* 3446A4 */
#define DATASTREAM(base) ((DataInputStream *)((char *)(base) - __builtin_offsetof(DataInputStream, base_vtbl)))
#define VTORDISP(base) ((InputStream *)((char *)(base) - DATASTREAM(base)->vtordisp))

/* 10C3F0: DataInputStream_seekStart */
void DataInputStream_seekStart(InputStream *base, byte *success)
{
    if (DATASTREAM(base)->_is) V_InputStream_seekStart(DATASTREAM(base)->_is, success);
    else *success = FALSE;
}

/* 10C410: DataInputStream_seekRelative */
void DataInputStream_seekRelative(InputStream *base, int count, byte *success)
{
    if (DATASTREAM(base)->_is) V_InputStream_seekRelative(DATASTREAM(base)->_is, count, success);
    else *success = FALSE;
}

/* 10C430: DataInputStream_seekEnd */
void DataInputStream_seekEnd(InputStream *base, byte *success)
{
    if (DATASTREAM(base)->_is) V_InputStream_seekEnd(DATASTREAM(base)->_is, success);
    else *success = FALSE;
}

/* 10C450: DataInputStream_getAvailable */
int DataInputStream_getAvailable(InputStream *base, byte *success)
{
    if (DATASTREAM(base)->_is) return V_InputStream_getAvailable(DATASTREAM(base)->_is, success);
    *success = FALSE;
    return 0;
}

/* 10C470: DataInputStream_readUChars */
void DataInputStream_readUChars(InputStream *base, byte *buf, int count, byte *success)
{
    if (DATASTREAM(base)->_is) V_InputStream_readUChars(DATASTREAM(base)->_is, buf, count, success);
    else *success = FALSE;
}

/* 10C490: DataInputStream_close */
void DataInputStream_close(InputStream *base, byte *success)
{
    if (DATASTREAM(base)->_is) V_InputStream_close(DATASTREAM(base)->_is, success);
    else *success = FALSE;
}

/* 10C520: DataInputStream_readUChar */
byte DataInputStream_readUChar(InputStream *base, byte *success)
{
    if (DATASTREAM(base)->_is) return V_InputStream_readUChar(DATASTREAM(base)->_is, success);
    *success = FALSE;
    return 0;
}

/* 10C6B0: DataInputStream_seekStart_adjustor */
void DataInputStream_seekStart_adjustor(InputStream *base, byte *success) { DataInputStream_seekStart(VTORDISP(base), success); }

/* 10C6C0: DataInputStream_seekRelative_adjustor */
void DataInputStream_seekRelative_adjustor(InputStream *base, int count, byte *success) { DataInputStream_seekRelative(VTORDISP(base), count, success); }

/* 10C6D0: DataInputStream_seekEnd_adjustor */
void DataInputStream_seekEnd_adjustor(InputStream *base, byte *success) { DataInputStream_seekEnd(VTORDISP(base), success); }

/* 10C6E0: DataInputStream_getAvailable_adjustor */
int DataInputStream_getAvailable_adjustor(InputStream *base, byte *success) { return DataInputStream_getAvailable(VTORDISP(base), success); }

/* 10C6F0: DataInputStream_readUChars_adjustor */
void DataInputStream_readUChars_adjustor(InputStream *base, byte *buf, int count, byte *success) { DataInputStream_readUChars(VTORDISP(base), buf, count, success); }

/* 10C700: DataInputStream_readUChar_adjustor */
byte DataInputStream_readUChar_adjustor(InputStream *base, byte *success) { return DataInputStream_readUChar(VTORDISP(base), success); }

/* 10C710: DataInputStream_close_adjustor */
void DataInputStream_close_adjustor(InputStream *base, byte *success) { DataInputStream_close(VTORDISP(base), success); }

/* 10C4B0: DataInputStream_closeQuietly */
void DataInputStream_closeQuietly(DataInputStream *self)
{
    byte success;
    V_InputStream_close((char *)&self->vbtable + self->vbtable[1], &success);
}

/* 10C4D0: DataInputStream_readBool */
byte DataInputStream_readBool(DataInputStream *self, byte *success)
{
    if (self->_is) return V_InputStream_readUChar(self->_is, success) != 0;
    *success = FALSE;
    return FALSE;
}

/* 10C500: DataInputStream_readChar */
char DataInputStream_readChar(DataInputStream *self, byte *success)
{
    if (self->_is) return V_InputStream_readUChar(self->_is, success);
    *success = FALSE;
    return 0;
}

/* 10C540: DataInputStream_readShort (also readUShort) */
short DataInputStream_readShort(DataInputStream *self, byte *success)
{
    short value;
    if (!self->_is) {
        *success = FALSE;
        return 0;
    }
    V_InputStream_readUChars(self->_is, &value, sizeof(value), success);
    return value;
}

/* 10C570: DataInputStream_readInt (also readUInt, readLong, readULong) */
int DataInputStream_readInt(DataInputStream *self, byte *success)
{
    int value;
    if (!self->_is) {
        *success = FALSE;
        return 0;
    }
    V_InputStream_readUChars(self->_is, &value, sizeof(value), success);
    return value;
}

/* 10C5A0: DataInputStream_readFloat */
float DataInputStream_readFloat(DataInputStream *self, byte *success)
{
    float value;
    if (!self->_is) {
        *success = FALSE;
        return 0;
    }
    V_InputStream_readUChars(self->_is, &value, sizeof(value), success);
    return value;
}

/* 10C5D0: DataInputStream_readDouble */
double DataInputStream_readDouble(DataInputStream *self, byte *success)
{
    double value;
    if (!self->_is) {
        *success = FALSE;
        return 0;
    }
    V_InputStream_readUChars(self->_is, &value, sizeof(value), success);
    return value;
}

/* 10C610: DataInputStream_readLine - a line that is too long for the buffer is skipped to its end */
void DataInputStream_readLine(DataInputStream *self, char *buf, int bufLen, byte *success)
{
    byte ch;
    int i;
    if (!self->_is) {
        *success = FALSE;
        return;
    }
    for (i = 0; i < bufLen; i++) {
        buf[i] = 0;
        V_InputStream_readUChars(self->_is, &ch, 1, success);
        if (!*success) return;
        if (ch == '\n') {
            *success = TRUE;
            return;
        }
        buf[i] = ch;
    }
    for (;;) {
        V_InputStream_readUChars(self->_is, &ch, 1, success);
        if (!*success) return;
        if (ch == '\n') {
            *success = TRUE;
            return;
        }
    }
}

enum { TGA_TRUECOLOR = 2, TGA_TRUECOLOR_RLE = 10 };

/* one pixel of a TGA file, blue first */
static inline int readPixel(InputStream *in, int pixelSize, byte *pixel)
{
    byte ok;
    pixel[2] = DataInputStream_readUChar(in, &ok);
    if (!ok) return FALSE;
    pixel[1] = DataInputStream_readUChar(in, &ok);
    if (!ok) return FALSE;
    pixel[0] = DataInputStream_readUChar(in, &ok);
    if (!ok) return FALSE;
    pixel[3] = 255;
    if (pixelSize == 32) {
        pixel[3] = DataInputStream_readUChar(in, &ok);
        if (!ok) return FALSE;
    }
    return TRUE;
}

/* 108E10: BitmapTGA_loadTGA */
byte BitmapTGA_loadTGA(BitmapTGA *self, InputStream *is, int invertAlpha)
{
    DataInputStream dis;
    InputStream *in = (InputStream *)&dis.base_vtbl;
    byte ok, idLength, colorMapType, imageType, pixelSize, *dest;
    int columns, rows, row, column, i;
    if (!is) return FALSE;
    dis.vtbl = DataInputStream_vtbl;
    dis.vbtable = DataInputStream_vbtable;
    dis.base_vtbl = DataInputStream_base_vtbl;
    dis.vtordisp = 0;
    dis._is = is;
    ok = FALSE;
    /* the header */
    idLength = V_InputStream_readUChar(is, &ok);
    if (!ok) return FALSE;
    colorMapType = V_InputStream_readUChar(is, &ok);
    if (!ok) return FALSE;
    imageType = V_InputStream_readUChar(is, &ok);
    if (!ok) return FALSE;
    DataInputStream_readShort(&dis, &ok);            /* color map: index, length, size */
    if (!ok) return FALSE;
    DataInputStream_readShort(&dis, &ok);
    if (!ok) return FALSE;
    DataInputStream_readUChar(in, &ok);
    if (!ok) return FALSE;
    DataInputStream_readShort(&dis, &ok);            /* origin */
    if (!ok) return FALSE;
    DataInputStream_readShort(&dis, &ok);
    if (!ok) return FALSE;
    columns = (unsigned short)DataInputStream_readShort(&dis, &ok);
    if (!ok) return FALSE;
    rows = (unsigned short)DataInputStream_readShort(&dis, &ok);
    if (!ok) return FALSE;
    pixelSize = DataInputStream_readUChar(in, &ok);
    if (!ok) return FALSE;
    DataInputStream_readUChar(in, &ok);              /* attributes */
    if (!ok) return FALSE;
    if (imageType != TGA_TRUECOLOR && imageType != TGA_TRUECOLOR_RLE) return FALSE;
    if (colorMapType != 0) return FALSE;
    if (pixelSize != 24 && pixelSize != 32) return FALSE;
    V_Image_setSize(self, columns, rows);
    if (!self->_rgba) return FALSE;
    if (idLength) V_InputStream_seekRelative(is, idLength, &ok);
    if (imageType == TGA_TRUECOLOR) {            /* sic: here invertAlpha means the opposite */
        for (row = rows - 1; row >= 0; row--) {
            dest = &self->_rgba[row * columns * 4];
            for (column = 0; column < columns; column++, dest += 4) {
                if (!readPixel(in, pixelSize, dest)) return FALSE;
                if (pixelSize == 32 && !(byte)invertAlpha) dest[3] = 255 - dest[3];
            }
        }
        return TRUE;
    }
    for (row = rows - 1; row >= 0; row--) {
        dest = &self->_rgba[row * columns * 4];
        for (column = 0; column < columns; ) {
            byte packet = DataInputStream_readUChar(in, &ok), pixel[4];
            int count = (packet & 0x7F) + 1, repeat = packet & 0x80;
            if (!ok) return FALSE;
            if (repeat) {
                if (!readPixel(in, pixelSize, pixel)) return FALSE;
                if ((byte)invertAlpha) pixel[3] = 255 - pixel[3];
            }
            while (count-- > 0) {
                if (repeat) for (i = 0; i < 4; i++) dest[i] = pixel[i];
                else {
                    if (!readPixel(in, pixelSize, dest)) return FALSE;
                    if ((byte)invertAlpha) dest[3] = 255 - dest[3];
                }
                dest += 4;
                if (++column == columns) {           /* packets run across the end of a row */
                    column = 0;
                    if (row <= 0) return TRUE;
                    row--;
                    dest = &self->_rgba[row * columns * 4];
                }
            }
        }
    }
    return TRUE;
}
