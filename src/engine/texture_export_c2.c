/* texture_export_c2.c - a tool for the people who built the maps: with the cvar cl_exportprecaches the game writes every texture that it
 * loads to a .bmp file, from which the .xpr files were made (decompiled from default.xbe) */
#include "../ui/xboxui_client_c2.h"
GLOBAL(char, gl_lasttexturename[]);             /* 526BE8: name of the texture that is being loaded */
GLOBAL(cvar_t, cv_cl_exportprecaches);             /* 37A5C8 */
GLOBAL(const char *, g_pszLevelName);           /* 55209C */
GLOBAL(IFileSystem *, g_pFileSystem);           /* 438C28 */
void COM_CreatePath(char *path);
int Q_snprintf(char *buffer, int size, const char *format, ...);
char *strrchr(const char *, int);
char *strstr(const char *, const char *);
void Texture_NameInModelFolder(char *path);
void Texture_NameWithoutSuffix(char *path);
void Texture_WriteBitmap(const char *path, const byte *pixels, int width, int height);
#define MAX_PATH_XB 260

static void FixSlashes(char *path) { for (; *path; path++) if (*path == '/') *path = '\\'; }

/* 0C33E0: Texture_NameInModelFolder - "models/x.mdl_skin.bmp" becomes "models/x/_skin.bmp" */
void Texture_NameInModelFolder(char *path)
{
    char *copy = malloc(strlen_(path) + 1), *dot;
    strcpy_(copy, path);
    dot = strstr(copy, ".mdl");
    *dot = '/';
    strcpy_(dot + 1, strstr(path, ".mdl") + 4);
    strcpy_(path, copy);
    free(copy);
}

/* 0C3460: Texture_NameWithoutSuffix - moves the text after the last '_' to the place of the extension and adds ".bmp" */
void Texture_NameWithoutSuffix(char *path)
{
    char *copy = malloc(strlen_(path) + 1), *number, *dot;
    strcpy_(copy, path);
    number = strrchr(copy, '_');
    dot = strrchr(path, '.');
    if (number && dot) {
        strcpy_(dot, number);
        strcpy_(path + strlen_(path), ".bmp");
    }
    free(copy);
}

/* 0C34F0: Texture_ExportSprite */
void Texture_ExportSprite(const byte *pixels, int width, int height)
{
    char path[MAX_PATH_XB];
    Q_snprintf(path, sizeof path, "%s", gl_lasttexturename);
    Texture_NameWithoutSuffix(path);
    FixSlashes(path);
    COM_CreatePath(path);
    if (cv_cl_exportprecaches.value != 0) Texture_WriteBitmap(path, pixels, width, height);
}

/* 0C35A0: Texture_ExportSkin - of a model */
void Texture_ExportSkin(const byte *pixels, int width, int height)
{
    char path[MAX_PATH_XB];
    Q_snprintf(path, sizeof path, "%s", gl_lasttexturename);
    Texture_NameInModelFolder(path);
    FixSlashes(path);
    COM_CreatePath(path);
    if (cv_cl_exportprecaches.value != 0) Texture_WriteBitmap(path, pixels, width, height);
}

/* 0C3650: Texture_ExportLightmap */
void Texture_ExportLightmap(const byte *pixels, int width, int height)
{
    char path[MAX_PATH_XB];
    Q_snprintf(path, sizeof path, "lightmaps/%s/%s.bmp", g_pszLevelName, gl_lasttexturename);
    FixSlashes(path);
    COM_CreatePath(path);
    if (cv_cl_exportprecaches.value != 0) Texture_WriteBitmap(path, pixels, width, height);
}

/* 0C3700: Texture_WriteBitmap - not really a .bmp file: a small header, then the pixels as blue, green, red, alpha */
void Texture_WriteBitmap(const char *path, const byte *pixels, int width, int height)
{
    typedef struct { char id[6]; int width, height; } __attribute__((packed)) BitmapHeader;
    int count = width * height, size = count * 4, i;
    byte *copy = malloc(size), *p, red;
    BitmapHeader *header;
    void *file;
    memcpy(copy, pixels, size);
    file = V_IFileSystem_Open(g_pFileSystem, path, "wb", NULL);
    header = malloc(16);
    memcpy(header->id, "SPRJPW", sizeof header->id);
    header->width = width;
    header->height = height;
    V_IFileSystem_Write(g_pFileSystem, header, sizeof *header, file);
    for (i = 0, p = copy; i < count; i++, p += 4) {
        red = p[0];
        p[0] = p[2];
        p[2] = red;
    }
    V_IFileSystem_Write(g_pFileSystem, copy, size, file);
    V_IFileSystem_Close(g_pFileSystem, file);
    free(copy);
    free(header);
}
