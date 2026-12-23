/* bmp_w51.c - LoadBMP8 (GoldSrc's 8-bit .bmp loader; agent w51) */
#include "cdll_w51.h"

#pragma pack(push, 2)
typedef struct { unsigned short bfType; unsigned int bfSize; unsigned short bfReserved1, bfReserved2; unsigned int bfOffBits; } w51_bmfh_t;
#pragma pack(pop)
typedef struct { unsigned int biSize; int biWidth, biHeight; unsigned short biPlanes, biBitCount; unsigned int biCompression,
                 biSizeImage; int biXPelsPerMeter, biYPelsPerMeter; unsigned int biClrUsed, biClrImportant; } w51_bmih_t;

/* 01BBC0: LoadBMP8 (eax = ppbPalette): palette as 256 RGB triples, the rows flipped to top-down; the file is closed
 * (except when reading the bits fails: then nothing is freed or closed) */
void LoadBMP8(FileHandle_t file, unsigned char **ppbPalette, unsigned char **ppbBits, int *width, int *height)
{
    typedef unsigned int (FS_THISCALL *fs_tell_t)(IFileSystem *fs, FileHandle_t f);
    w51_bmih_t bmih;
    w51_bmfh_t bmfh;
    unsigned char rgrgbPalette[256][4];
    unsigned char *pb, *pbBmpBits, *pbPal, *dst;
    int cbPalBytes, cbBmpBits, biTrueWidth, i;
    *ppbBits = 0;
    *ppbPalette = 0;
    if (width) *width = 0;
    if (height) *height = 0;
    if (FS_Read(&bmfh, sizeof bmfh, file) != sizeof bmfh || bmfh.bfReserved1 || bmfh.bfReserved2) goto close;
    if (FS_Read(&bmih, sizeof bmih, file) != sizeof bmih || bmih.biSize != sizeof bmih || bmih.biPlanes != 1 ||
        bmih.biBitCount != 8 || bmih.biCompression) goto close;
    if (!bmih.biClrUsed) { bmih.biClrUsed = 256; cbPalBytes = 0x400; }
    else cbPalBytes = bmih.biClrUsed * 4;
    if (FS_Read(rgrgbPalette, cbPalBytes, file) != cbPalBytes) goto close;
    pbPal = malloc(0x300);
    *ppbPalette = pbPal;
    if (!pbPal) goto close;
    Q_memset(pbPal, 0, 0x300);
    for (i = 0; i < (int)bmih.biClrUsed; i++) {
        *pbPal++ = rgrgbPalette[i][2];
        *pbPal++ = rgrgbPalette[i][1];
        *pbPal++ = rgrgbPalette[i][0];
    }
    cbBmpBits = bmfh.bfSize - ((fs_tell_t)((void *const *)g_pFileSystem->vtbl)[0x38 / 4])(g_pFileSystem, file);
    pbBmpBits = malloc(cbBmpBits);
    if (FS_Read(pbBmpBits, cbBmpBits, file) != cbBmpBits) return;
    biTrueWidth = (bmih.biWidth + 3) & ~3;
    pb = malloc(cbBmpBits);
    *ppbBits = pb;
    pbBmpBits += (bmih.biHeight - 1) * biTrueWidth;
    for (i = 0, dst = pb; i < bmih.biHeight; i++) {
        memmove(dst, pbBmpBits, biTrueWidth);
        pbBmpBits -= biTrueWidth;
        dst += biTrueWidth;
    }
    free(pbBmpBits + biTrueWidth);
    if (width) *width = bmih.biWidth;
    if (height) *height = bmih.biHeight;
close:
    if (file) FS_Close(file);
}
