/* gl_mapimg_w52.c - the map overview image as a sprite model (agent w52) */
#include "r_w52.h"

void LoadBMP8(FileHandle_t file, unsigned char **ppbPalette, unsigned char **ppbBits, int *width, int *height);
                                            /* 01BBC0 (eax = ppbPalette; bmp_w51.c) */
int LoadTGA(const char *name, byte *targa_rgba, int bufferSize, int *width, int *height);   /* 057810 (ecx = name) */
model_t *Mod_FindName(const char *name, int trackCRC);   /* 048E40 (eax = name) */
void Mod_BuildSpriteFromFrames(model_t *mod, byte *data, int nx, int ny);   /* 04E5D0 */
void *malloc(unsigned int size);
void free(void *p);
int tolower(int c);
int strcmp(const char *a, const char *b);
typedef void (*w52_namehook_t)(const char **name);
GLOBAL(w52_namehook_t, g_pfnNameHook378624);   /* 378624: points at a shared no-op (1141E0) on the Xbox */
#if defined(DECOMP_TEST)
#define FS_THISCALL_W52 __attribute__((thiscall))
#else
#define FS_THISCALL_W52
#endif
typedef FileHandle_t (FS_THISCALL_W52 *w52_fs_open_t)(IFileSystem *fs, const char *name, const char *mode, const char *pathID);

/* 04E810: Mod_LoadMapImage: an overview image (.tga, or an 8-bit .bmp; pure green is transparent) whose sides are
 * multiples of 128, cut into 128 x 128 tiles (row by row) and made the sprite model of that (lower-case) name;
 * NULL with a message when it cannot be loaded */
model_t *Mod_LoadMapImage(const char *name)
{
    char lname[260];
    byte *buf, *tiles, *pal = 0, *bits = 0, *p;
    int *src, *row, *dst;
    int width, height, count, len, i, x, y, tx, ty, type;
    model_t *mod;
    FileHandle_t f;

    g_pfnNameHook378624(&name);
    {                                           /* Q_strncpy(lname, name, 259) */
        const char *s = name;
        char *d = lname;
        int n = 259;
        if (*s) {
            do {
                if (n-- == 0)
                    break;
                *d++ = *s++;
            } while (*s);
            if (n > 0)
                *d = 0;
        } else
            *d = 0;
    }
    lname[259] = 0;
    for (p = (byte *)lname; *p; p++)
        *p = tolower((char)*p);
    mod = Mod_FindName(lname, 0);
    mod->needload = 0;
    for (len = 0; lname[len]; len++)
        ;
    if (!strcmp(&lname[len - 3], "tga"))
        type = 4;
    else {
        for (len = 0; lname[len]; len++)
            ;
        if (strcmp(&lname[len - 3], "bmp")) {
            Sys_Error("Unsupported map image file format.\n");
            return 0;
        }
        type = 1;
    }
    buf = malloc(0x300000);
    if (!buf) {
        Sys_Error("Not enough memory to load map images (1)");
        return 0;
    }
    if (type == 4) {
        if (!LoadTGA(lname, buf, 0x300000, &width, &height)) {
            Con_Printf("Couldn't open %s\n", name);
            free(buf);
            free(0);
            return 0;
        }
        count = width * height;
        for (i = 0; i < count; i++)             /* pure green is transparent */
            if (buf[i * 4] == 0 && buf[i * 4 + 1] == 0xFF && buf[i * 4 + 2] == 0)
                ((int *)buf)[i] = 0;
    } else {
        f = ((w52_fs_open_t)((void *const *)g_pFileSystem->vtbl)[0x2C / 4])(g_pFileSystem, lname, "rb", 0);
        if (!f) {
            Con_Printf("Couldn't open %s\n", lname);
            free(buf);
            free(0);
            return 0;
        }
        LoadBMP8(f, &pal, &bits, &width, &height);
        count = width * height;
        for (i = 0; i < count; i++) {
            p = pal + bits[i] * 3;
            buf[i * 4] = p[0];
            buf[i * 4 + 1] = p[1];
            buf[i * 4 + 2] = p[2];
            if (p[0] == 0 && p[1] == 0xFF && p[2] == 0)
                ((int *)buf)[i] = 0;
            else
                buf[i * 4 + 3] = 0xFF;
        }
        if (bits)
            free(bits);
        if (pal)
            free(pal);
    }
    if (!count || width % 128 || height % 128) {
        Con_Printf("Wrong map image dimesions in %s\n", lname);
        free(buf);
        free(0);
        return 0;
    }
    tiles = malloc(0x300000);
    if (!tiles) {
        Sys_Error("Not enough memory to load map images (2)");
        return 0;
    }
    dst = (int *)tiles;
    row = (int *)buf;
    for (ty = 0; ty < height; ty += 128, row += width * 128)
        for (tx = 0, src = row; tx < width; tx += 128, src = row + tx)
            for (y = 0; y < 128; y++, src += width - 128)
                for (x = 0; x < 128; x++)
                    *dst++ = *src++;
    Mod_BuildSpriteFromFrames(mod, tiles, width / 128, height / 128);
    free(buf);
    free(tiles);
    return mod;
}
