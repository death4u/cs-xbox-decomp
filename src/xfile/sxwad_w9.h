/* sxwad_w9.h - the game's own archive reader (0x1FB9F0-0x1FD9E0): .SXWad files (maps, FrontEnd.sxwad), read with
 * overlapped XAPI reads into two 128 KB buffers and inflated with zlib 1.1.4 (the zlib copy at 0x240000 is a library:
 * inflate 24099A, inflateInit_ 240983, inflateEnd 240860).
 *
 * File format (little endian):
 *   header   { u32 version; u32 count; u32 table_end; u32 flags; }   flags bit0 clear = entries compressed (+0x128)
 *   count x  { u32 size; u32 csize; u32 offset; u32 namelen; char name[(namelen + 4) & ~3]; }
 * size == 0xFFFFFFFF marks an entry that cannot be read.  Names are stored lower case, '\\' separated.
 *
 * The directory is a std::map<std::string, sxwad_entry_t> (MSVC 7.1 <xtree>, red-black tree with a head node). */
#ifndef SXWAD_W9_H
#define SXWAD_W9_H
#include "w9_test_redirect.h"
#include "../platform/xapi/xapi.h"
#include "msvc_stl_w9.h"

/* map<string, sxwad_entry_t>::value_type second */
typedef struct { unsigned offset, csize, size; } sxwad_entry_t;

/* _Tree node of map<string, sxwad_entry_t> (0x38) */
typedef struct sxwad_node_s {
    struct sxwad_node_s *left, *parent, *right;   /* 00 */
    msvc_string key;                              /* 0C */
    sxwad_entry_t val;                            /* 28 */
    char color;                                   /* 34: 0 red, 1 black */
    char isnil;                                   /* 35: the head node */
} sxwad_node_t;
typedef struct { void *alval; sxwad_node_t *head; unsigned size; } sxwad_map_t;   /* head->parent = root */

/* zlib 1.1.4 z_stream (0x38; same layout as later zlib versions on a 32-bit target) */
typedef struct {
    const unsigned char *next_in; unsigned avail_in; unsigned total_in;
    unsigned char *next_out; unsigned avail_out; unsigned total_out;
    char *msg; void *state;
    void *zalloc, *zfree, *opaque;
    int data_type; unsigned adler, reserved;
} sx_zstream_t;
/* zlib (library, not decompiled; the Vita build links zlib) */
int inflate(void *strm, int flush);                                  /* 24099A */
int inflateEnd(void *strm);                                          /* 240860 */
int inflateInit_(void *strm, const char *version, int stream_size);  /* 240983 */
#define Z_OK 0
#define Z_STREAM_END 1
#define Z_SYNC_FLUSH 2

#define SXWAD_BUFSIZE 0x20000

typedef void (*sxwad_fatal_fn)(void *ctx, const char *path);
typedef void (*sxwad_print_fn)(void *ctx, const char *text);
typedef void (*sxwad_wait_fn)(void *ctx);

typedef struct sxwad_s {
    void *names_alval; msvc_string *names_first, *names_last, *names_end;  /* 000: vector<string> (unused: resized to 0) */
    sxwad_map_t dir;                     /* 010: name -> entry */
    char path[0x104];                    /* 01C */
    HANDLE file;                         /* 120 */
    DWORD filesize;                      /* 124 */
    unsigned char compressed;            /* 128: header flags bit 0 clear */
    unsigned char flag2;                 /* 129: header flags bit 1 */
    char name[0x106];                    /* 12A: the open entry */
    unsigned ent_offset;                 /* 230 */
    unsigned ent_csize;                  /* 234 */
    unsigned ent_size;                   /* 238 */
    unsigned in_used;                    /* 23C: compressed bytes handed to zlib so far */
    unsigned out_pos;                    /* 240: uncompressed position */
    unsigned char open;                  /* 244: an entry is open (zlib stream live) */
    sx_zstream_t zs;                     /* 248 */
    unsigned char *buf0; unsigned buf0_pos, buf0_len;   /* 280: the buffer being consumed (file offset, bytes) */
    unsigned char *buf1; unsigned buf1_pos, buf1_len;   /* 28C: the buffer being read ahead */
    OVERLAPPED ovl;                      /* 298: read-ahead into buf1 */
    sxwad_fatal_fn fatal; void *fatal_ctx;   /* 2AC */
    sxwad_print_fn print; void *print_ctx;   /* 2B4 */
    sxwad_wait_fn wait; void *wait_ctx;      /* 2BC */
} sxwad_t;                               /* 2C4 */

/* defaults for every archive (set by the engine) */
GLOBAL(sxwad_fatal_fn, g_sxwad_fatal);   GLOBAL(void *, g_sxwad_fatal_ctx);
GLOBAL(sxwad_print_fn, g_sxwad_print);   GLOBAL(void *, g_sxwad_print_ctx);
GLOBAL(sxwad_wait_fn, g_sxwad_wait);     GLOBAL(void *, g_sxwad_wait_ctx);
GLOBAL(unsigned char, g_sxwad_skipbuf[0x1000]);   /* 5CFDF8: forward seeks inflate into this */

sxwad_t *SXWad_Construct(sxwad_t *w);
sxwad_t *SXWad_ConstructOpen(sxwad_t *w, const char *path);
void SXWad_Open(sxwad_t *w, const char *path);
void SXWad_Destruct(sxwad_t *w);
void SXWad_Fatal(sxwad_t *w);
void SXWad_WaitIO(sxwad_t *w, OVERLAPPED *ov, DWORD *got);
void SXWad_NextBuffer(sxwad_t *w);
void SXWad_ReadAt(sxwad_t *w, unsigned pos);
void SXWad_Warning(sxwad_t *w, const char *fmt, ...);
void SXWad_FixName(const char *src, char *dst);
int SXWad_Exists(sxwad_t *w, const char *name);
unsigned SXWad_EntrySize(sxwad_t *w, const char *name);
int SXWad_OpenEntry(sxwad_t *w, const char *name);
void SXWad_CloseEntry(sxwad_t *w);
unsigned SXWad_Read(sxwad_t *w, void *buf, unsigned len);
unsigned SXWad_Seek(sxwad_t *w, unsigned pos);
sxwad_t **SXWad_New(sxwad_t **out);
sxwad_t **SXWad_NewOpen(sxwad_t **out, const char *path);
void SXWad_Delete(sxwad_t **pw);
void SXWad_CloseEntryP(sxwad_t **pw);

/* the directory map */
sxwad_node_t *SXDir_LowerBound(sxwad_map_t *m, const msvc_string *key);
sxwad_node_t **SXDir_Find(sxwad_map_t *m, const msvc_string *key, sxwad_node_t **out);
sxwad_entry_t *SXDir_Index(sxwad_map_t *m, const msvc_string *key);
#endif
