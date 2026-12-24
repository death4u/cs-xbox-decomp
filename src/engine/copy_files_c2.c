/* copy_files_c2.c - copying files from the disc to the hard disk with overlapped reads and writes, two buffers in turn */
#include "mathlib.h"
#ifndef NULL
#define NULL ((void *)0)
#endif
typedef unsigned char byte;
#define FILE_INVALID ((void *)-1)
#define GENERIC_READ 0x80000000
#define GENERIC_WRITE 0x40000000
enum { CREATE_ALWAYS = 2, OPEN_EXISTING = 3 };
enum { FILE_ATTRIBUTE_DIRECTORY = 0x10, FILE_ATTRIBUTE_NORMAL = 0x80, ERROR_FILE_NOT_FOUND = 2 };
#define FILE_FLAG_OVERLAPPED 0x40000000
#define FILE_FLAG_NO_BUFFERING 0x20000000
#define FILE_ATTRIBUTE_READONLY 1
typedef struct { unsigned low, high; } filetime_t;
typedef struct { unsigned internal, internalHigh; long long offset; void *event; } __attribute__((packed, aligned(4))) overlapped_t;
typedef struct { unsigned attributes; filetime_t created, accessed, written; unsigned sizeHigh, sizeLow; } fileattributes_t;
typedef struct { fileattributes_t file; unsigned reserved[2]; char name[260]; char alternateName[14]; } finddata_t;
_Static_assert(__builtin_offsetof(finddata_t, name) == 0x2C && sizeof(overlapped_t) == 0x14, "Win32 structures");
void *CreateFileA(const char *name, unsigned access, int share, void *security, int creation, unsigned flags, void *templateFile);
int CloseHandle_xb(void *handle);
int ReadFile(void *file, void *buffer, int size, unsigned *read, overlapped_t *overlapped);
int WriteFile_xb(void *file, const void *data, int size, unsigned *written, overlapped_t *overlapped);
int GetOverlappedResult(void *file, overlapped_t *overlapped, int *bytes, int wait);
int GetFileTime(void *file, filetime_t *created, filetime_t *accessed, filetime_t *written);
int SetFileTime(void *file, const filetime_t *created, const filetime_t *accessed, const filetime_t *written);
int CompareFileTime(const filetime_t *a, const filetime_t *b);
unsigned GetFileSize(void *file, unsigned *high);
int SetFilePointerEx(void *file, long long distance, long long *position, int method);   /* (the test thunk reads the 64-bit distance as two stack words) */
int SetEndOfFile_xb(void *file);
int DeleteFile_xb(const char *name);
int GetFileAttributesExA(const char *name, int level, fileattributes_t *data);
int GetLastError(void);
int CreateDirectoryA(const char *path, void *security);
void *FindFirstFile_xb(const char *wildcard, finddata_t *data);
int FindNextFile_xb(void *handle, finddata_t *data);
void Sleep_xb(int milliseconds);
int sprintf(char *buffer, const char *format, ...);
void *malloc(unsigned size);
void free(void *memory);
GLOBAL(byte *, g_pCopyBuffer);                       /* 55204C: twice g_nCopyBufferSize */
GLOBAL(int, g_nCopyBufferSize);                      /* 37A1F4 */
GLOBAL(int, g_nCopySectorSize);                      /* 37A1F8 */
typedef struct { int buffer; int64_a4 offset; overlapped_t overlapped; int pad; byte pending, ready; } copyside_t;    /* pending: an operation runs; ready: for the next */

/* 0BD0C0: CopyFileOverlapped */
byte CopyFileOverlapped(const char *from, const char *to)
{
    struct { byte *data; byte full; int size; } buffers[2] = { { 0 } };
    copyside_t reading = { 0 }, writing = { 0 };
    long long size, aligned;
    unsigned sizeHigh;
    int bytes, bufferSize = g_nCopyBufferSize;
    filetime_t created;
    byte ownBuffer = 0;
    void *in, *out;
    in = CreateFileA(from, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_FLAG_OVERLAPPED | FILE_FLAG_NO_BUFFERING | FILE_ATTRIBUTE_READONLY, NULL);
    if (in == FILE_INVALID || !GetFileTime(in, &created, NULL, NULL)) return 0;      /* sic: the file stays open */
    out = CreateFileA(to, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_FLAG_OVERLAPPED | FILE_FLAG_NO_BUFFERING | FILE_ATTRIBUTE_NORMAL, NULL);
    if (out == FILE_INVALID) {
        CloseHandle_xb(in);
        return 0;
    }
    size = GetFileSize(in, &sizeHigh);
    if (size == 0) {
        CloseHandle_xb(out);
        CloseHandle_xb(in);
        DeleteFile_xb(to);
        return 0;
    }
    size |= (long long)sizeHigh << 32;
    aligned = size;
    if (size / g_nCopySectorSize * g_nCopySectorSize != size) aligned = (size / g_nCopySectorSize + 1) * g_nCopySectorSize;
    SetFilePointerEx(out, (long long)aligned, NULL, 0);
    if (!SetEndOfFile_xb(out)) {
        GetLastError();
        CloseHandle_xb(out);
        CloseHandle_xb(in);
        DeleteFile_xb(to);
        return 0;
    }
    if (!g_pCopyBuffer) {
        g_pCopyBuffer = malloc(g_nCopyBufferSize * 2);
        ownBuffer = 1;
    }
    buffers[0].data = g_pCopyBuffer;
    buffers[1].data = g_pCopyBuffer + bufferSize;
    reading.ready = 1;
    writing.ready = 1;
    for (;;) {
        if (reading.pending && GetOverlappedResult(in, &reading.overlapped, &bytes, 0)) {
            reading.offset += bytes;
            buffers[reading.buffer].full = 1;
            buffers[reading.buffer].size = bytes;
            reading.buffer = !reading.buffer;
            reading.pending = 0;
            if (bytes == bufferSize) reading.ready = 1;           /* less: this was the end */
        }
        if (reading.ready && !buffers[reading.buffer].full) {
            reading.overlapped.offset = reading.offset;
            ReadFile(in, buffers[reading.buffer].data, bufferSize, NULL, &reading.overlapped);
            reading.pending = 1;
            reading.ready = 0;
        }
        if (writing.pending && GetOverlappedResult(out, &writing.overlapped, &bytes, 0)) {
            writing.offset += bytes;
            buffers[writing.buffer].full = 0;
            writing.buffer = !writing.buffer;
            writing.pending = 0;
            writing.ready = 1;
            if (!reading.pending && !reading.ready && !buffers[writing.buffer].full) break;
        }
        if (writing.ready && buffers[writing.buffer].full) {
            int count = buffers[writing.buffer].size;
            writing.overlapped.offset = writing.offset;
            if (count != count / g_nCopySectorSize * g_nCopySectorSize) count = (count / g_nCopySectorSize + 1) * g_nCopySectorSize;
            WriteFile_xb(out, buffers[writing.buffer].data, count, NULL, &writing.overlapped);
            writing.pending = 1;
            writing.ready = 0;
        }
        Sleep_xb(0);
    }
    if (ownBuffer) {
        if (g_pCopyBuffer) free(g_pCopyBuffer);
        g_pCopyBuffer = NULL;
    }
    SetFileTime(out, &created, NULL, NULL);
    CloseHandle_xb(out);
    CloseHandle_xb(in);
    if (aligned != size) {                                        /* cut off what is too much in the last sector */
        void *file = CreateFileA(to, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (file == FILE_INVALID) {
            DeleteFile_xb(to);
            return 0;
        }
        SetFilePointerEx(file, (long long)size, NULL, 0);
        SetEndOfFile_xb(file);
        CloseHandle_xb(file);
    }
    return 1;
}

static inline char *endOf(char *text) { while (*text) text++; return text; }

/* 0BD580: CopyDirectoryFiles - onlyChanged: files with the same time and size are left alone */
byte CopyDirectoryFiles(const char *from, const char *to, byte subdirectories, byte onlyChanged)
{
    char source[1024], destination[1024], wildcard[1024], *end;
    finddata_t found;
    fileattributes_t existing;
    void *search;
    CreateDirectoryA(to, NULL);
    sprintf(wildcard, "%s*.*", from);
    search = FindFirstFile_xb(wildcard, &found);
    if (search == FILE_INVALID) return GetLastError() == ERROR_FILE_NOT_FOUND;
    do {
        sprintf(source, "%s%s", from, found.name);
        sprintf(destination, "%s%s", to, found.name);
        if (found.file.attributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (subdirectories) {
                end = endOf(source);
                end[0] = '\\';
                end[1] = 0;
                end = endOf(destination);
                end[0] = '\\';
                end[1] = 0;
                if (!CopyDirectoryFiles(source, destination, subdirectories, onlyChanged)) return 0;
            }
        } else if (!(onlyChanged && GetFileAttributesExA(destination, 0, &existing) && CompareFileTime(&existing.created, &found.file.created) == 0
                && existing.sizeLow == found.file.sizeLow && existing.sizeHigh == found.file.sizeHigh))
            CopyFileOverlapped(source, destination);
    } while (FindNextFile_xb(search, &found));
    CloseHandle_xb(search);
    return 1;
}

/* 0BD770: CopyDirectory - always true */
byte CopyDirectory(const char *from, const char *to, int subdirectories, int onlyChanged)
{
    byte ownBuffer = 0;
    if (!g_pCopyBuffer) {
        g_pCopyBuffer = malloc(g_nCopyBufferSize * 2);
        ownBuffer = 1;
    }
    CopyDirectoryFiles(from, to, subdirectories, onlyChanged);
    if (ownBuffer) {
        if (g_pCopyBuffer) free(g_pCopyBuffer);
        g_pCopyBuffer = NULL;
    }
    return 1;
}
