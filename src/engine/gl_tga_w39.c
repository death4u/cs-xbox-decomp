/* gl_tga_w39.c - the TGA loader (GoldSrc LoadTGA, used for the sky boxes), agent w39 */
#define W39_DEFINES_LoadTGA
#include "r_w39.h"

/* 057810: LoadTGA (ecx = name): an uncompressed (type 2) or run-length (type 10) 24 / 32-bit targa into targa_rgba as
 * top-down RGBA.  COM_LoadFile is inlined (usehunk 5: malloc); the Xbox build passes the loader's locals to two debug
 * hooks (3785FC / 378604, both the no-op 1141E0) and takes COM_FileBase of the name for hunk names: left out. */
int LoadTGA(const char *name, byte *targa_rgba, int bufferSize, int *width, int *height)
{
    void *f;
    int len, columns, rows, row, column;
    byte *filebuf, *buf_p, *pixbuf;
    byte red, green, blue, alphabyte, packetHeader, packetSize, j;

    f = W39_FS->vtbl->Open(W39_FS, name, "rb", 0);
    if (!f)
        return 0;
    len = W39_FS->vtbl->Size(W39_FS, f);
    filebuf = malloc(len + 1);
    if (!filebuf) {
        Sys_Error("COM_LoadFile: not enough space for %s", name);
        W39_FS->vtbl->Close(W39_FS, f);
        return 0;
    }
    filebuf[len] = 0;
    W39_FS->vtbl->Read(W39_FS, filebuf, len, f);
    W39_FS->vtbl->Close(W39_FS, f);
    if (width)
        *width = 0;
    if (height)
        *height = 0;

    buf_p = filebuf;
    targa_header.id_length = buf_p[0];
    targa_header.colormap_type = buf_p[1];
    targa_header.image_type = buf_p[2];
    targa_header.colormap_index = buf_p[3] + buf_p[4] * 256;
    targa_header.colormap_length = buf_p[5] + buf_p[6] * 256;
    targa_header.colormap_size = buf_p[7];
    targa_header.x_origin = buf_p[8] + buf_p[9] * 256;
    targa_header.y_origin = buf_p[10] + buf_p[11] * 256;
    targa_header.width = buf_p[12] + buf_p[13] * 256;
    targa_header.height = buf_p[14] + buf_p[15] * 256;
    targa_header.pixel_size = buf_p[16];
    targa_header.attributes = buf_p[17];
    buf_p += 18;
    if (targa_header.image_type != 2 && targa_header.image_type != 10)
        Sys_Error("LoadTGA: Only type 2 and 10 targa RGB images supported\n");
    if (targa_header.colormap_type != 0 || (targa_header.pixel_size != 32 && targa_header.pixel_size != 24))
        Sys_Error("Texture_LoadTGA: Only 32 or 24 bit images supported (no colormaps)\n");
    columns = targa_header.width;
    rows = targa_header.height;
    /* (as compiled: 3 when a 24-bit image has pixels, else 4) */
    if (bufferSize < ((targa_header.pixel_size == 24) * rows * columns ? 3 : 4))
        Sys_Error("TGA texture has the wrong size!\n");
    if (targa_header.id_length != 0)
        buf_p += targa_header.id_length;    /* skip the image comment */

    if (targa_header.image_type == 2) {     /* uncompressed, bottom-up */
        for (row = rows - 1; row >= 0; row--) {
            pixbuf = targa_rgba + row * columns * 4;
            for (column = 0; column < columns; column++) {
                switch (targa_header.pixel_size) {
                case 24:
                    blue = buf_p[0];
                    green = buf_p[1];
                    red = buf_p[2];
                    buf_p += 3;
                    *pixbuf++ = red;
                    *pixbuf++ = green;
                    *pixbuf++ = blue;
                    *pixbuf++ = 255;
                    break;
                case 32:
                    blue = buf_p[0];
                    green = buf_p[1];
                    red = buf_p[2];
                    alphabyte = buf_p[3];
                    buf_p += 4;
                    *pixbuf++ = red;
                    *pixbuf++ = green;
                    *pixbuf++ = blue;
                    *pixbuf++ = alphabyte;
                    break;
                }
            }
        }
    } else if (targa_header.image_type == 10) {    /* run-length encoded */
        for (row = rows - 1; row >= 0; row--) {
            pixbuf = targa_rgba + row * columns * 4;
            for (column = 0; column < columns;) {
                packetHeader = *buf_p++;
                packetSize = 1 + (packetHeader & 0x7F);
                if (packetHeader & 0x80) {  /* a run of one colour */
                    switch (targa_header.pixel_size) {
                    case 24:
                        blue = buf_p[0];
                        green = buf_p[1];
                        red = buf_p[2];
                        alphabyte = 255;
                        buf_p += 3;
                        break;
                    case 32:
                        blue = buf_p[0];
                        green = buf_p[1];
                        red = buf_p[2];
                        alphabyte = buf_p[3];
                        buf_p += 4;
                        break;
                    }
                    for (j = 0; j < packetSize; j++) {
                        *pixbuf++ = red;
                        *pixbuf++ = green;
                        *pixbuf++ = blue;
                        *pixbuf++ = alphabyte;
                        column++;
                        if (column == columns) {    /* the run goes on in the next row */
                            column = 0;
                            if (row > 0)
                                row--;
                            else
                                goto breakOut;
                            pixbuf = targa_rgba + row * columns * 4;
                        }
                    }
                } else {                    /* packetSize raw pixels */
                    for (j = 0; j < packetSize; j++) {
                        switch (targa_header.pixel_size) {
                        case 24:
                            blue = buf_p[0];
                            green = buf_p[1];
                            red = buf_p[2];
                            buf_p += 3;
                            *pixbuf++ = red;
                            *pixbuf++ = green;
                            *pixbuf++ = blue;
                            *pixbuf++ = 255;
                            break;
                        case 32:
                            blue = buf_p[0];
                            green = buf_p[1];
                            red = buf_p[2];
                            alphabyte = buf_p[3];
                            buf_p += 4;
                            *pixbuf++ = red;
                            *pixbuf++ = green;
                            *pixbuf++ = blue;
                            *pixbuf++ = alphabyte;
                            break;
                        }
                        column++;
                        if (column == columns) {
                            column = 0;
                            if (row > 0)
                                row--;
                            else
                                goto breakOut;
                            pixbuf = targa_rgba + row * columns * 4;
                        }
                    }
                }
            }
breakOut:;
        }
    }
    free(filebuf);
    if (width)
        *width = targa_header.width;
    if (height)
        *height = targa_header.height;
    return 1;
}
