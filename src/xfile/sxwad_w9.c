/* sxwad_w9.c - the game's .SXWad archive reader (agent w9).  See sxwad_w9.h for the file format and the object. */
#include <stdarg.h>
#include "sxwad_w9.h"
#include "plat_svt.h"
#include "sxdir_w9.h"
void *malloc(unsigned n);
void free(void *p);
int tolower(int c);
int vsprintf(char *buf, const char *fmt, va_list ap);

/* 1FB9F0: SXWad_Construct - an archive with no file open: empty directory, the two read buffers allocated */
sxwad_t *SXWad_Construct(sxwad_t *w)
{
    w->names_first = 0; w->names_last = 0; w->names_end = 0;
    w->dir.head = SXDir_BuyHead();
    w->dir.head->isnil = 1;
    w->dir.head->parent = w->dir.head;
    w->dir.head->left = w->dir.head;
    w->dir.head->right = w->dir.head;
    w->dir.size = 0;
    w->file = INVALID_HANDLE_VALUE;
    w->ent_offset = 0; w->ent_csize = 0; w->ent_size = 0; w->in_used = 0; w->out_pos = 0;
    w->open = 0;
    w->buf0 = malloc(SXWAD_BUFSIZE); w->buf0_pos = 0; w->buf0_len = 0;
    w->buf1 = malloc(SXWAD_BUFSIZE); w->buf1_pos = 0; w->buf1_len = 0;
    w->fatal = 0; w->print = 0; w->wait = 0;
    return w;
}

/* 1FBB10: SXWad_ConstructOpen - constructs and opens path */
sxwad_t *SXWad_ConstructOpen(sxwad_t *w, const char *path)
{
    SXWad_Construct(w);
    SXWad_Open(w, path);
    return w;
}

/* 1FBC00: SXWad_Open (ebx = w, edx = path) - opens the archive, reads its first 128 KB (and starts reading the next
 * 128 KB) and builds the directory from the entry table, which may run across buffers */
void SXWad_Open(sxwad_t *w, const char *path)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    OVERLAPPED ov;
    DWORD got;
    unsigned char tmp[0x11C];     /* an entry record split between two buffers */
    msvc_string key, empty;
    unsigned *hdr, *p, *q, count, i;
    char *d = w->path; const char *s = path;

    w->ovl.Internal = 0; w->ovl.InternalHigh = 0; w->ovl.Offset = 0; w->ovl.OffsetHigh = 0; w->ovl.hEvent = 0;
    while ((*d++ = *s++) != 0) {}
    w->file = CreateFileA(path, GENERIC_READ, 1, 0, OPEN_EXISTING, 0x68000000, 0);
    if (w->file == INVALID_HANDLE_VALUE) return;
    w->ovl.hEvent = CreateEventA(0, 1, 0, 0);
    w->filesize = GetFileSize(w->file, 0);
    ov.Internal = 0; ov.InternalHigh = 0; ov.Offset = 0; ov.OffsetHigh = 0; ov.hEvent = 0;
    w->buf0_pos = 0; w->buf0_len = SXWAD_BUFSIZE;
    w->buf1_pos = SXWAD_BUFSIZE; w->buf1_len = SXWAD_BUFSIZE;
    ov.hEvent = CreateEventA(0, 1, 0, 0);
    ov.Offset = 0;
    if (ReadFile(w->file, w->buf0, SXWAD_BUFSIZE, &got, &ov))
        SetEvent(ov.hEvent);
    else if (GetLastError() != ERROR_IO_PENDING) {
        CloseHandle(w->file);
        w->file = INVALID_HANDLE_VALUE;
        SXWad_Fatal(w);
    }
    w->ovl.Offset = SXWAD_BUFSIZE;
    if (ReadFile(w->file, w->buf1, SXWAD_BUFSIZE, &got, &w->ovl))
        SetEvent(w->ovl.hEvent);
    else if (GetLastError() != ERROR_IO_PENDING) {
        w->buf1_len = 0;
        SetEvent(w->ovl.hEvent);
    }
    SXWad_WaitIO(w, &ov, &got);
    CloseHandle(ov.hEvent);
    w->buf0_len = got;
    hdr = (unsigned *)w->buf0;
    count = hdr[1];
    w->flag2 = (hdr[3] >> 1) & 1;
    w->compressed = ~hdr[3] & 1;
    MSTR_INIT(&empty);
    SXNames_Resize(w, count, empty);
    p = (unsigned *)(w->buf0 + 0x10);
    for (i = 0; i < count; i++) {
        unsigned char *end = w->buf0 + w->buf0_len;
        unsigned size, csize, offset, namelen, j;
        char *name;
        if ((unsigned char *)(p + 4) > end || (q = (unsigned *)((unsigned char *)p + ((p[3] + 4) & ~3u) + 0x10), (unsigned char *)q > end)) {
            /* the record continues in the next buffer: put it together in tmp */
            unsigned n = (unsigned)(end - (unsigned char *)p), len, rest;
            int split_hdr = (unsigned char *)(p + 4) > end;
            for (j = 0; j < n; j++) tmp[j] = ((unsigned char *)p)[j];
            SXWad_NextBuffer(w);
            if (split_hdr) len = *(unsigned *)(w->buf0 - n + 0xC) + 4;
            else len = ((unsigned *)tmp)[3] + 4;
            rest = (len >> 2) * 4 + 0x10 - n;
            for (j = 0; j < rest; j++) tmp[n + j] = w->buf0[j];
            q = (unsigned *)(w->buf0 + rest);
            p = (unsigned *)tmp;
        }
        namelen = p[3]; csize = p[1]; size = p[0]; offset = p[2];
        name = (char *)(p + 4);
        for (j = 0; j < namelen; j++) name[j] = (char)tolower(name[j]);
        MSTR_INIT(&key);
        MStr_ConstructRange(name, &key, name + namelen);
        {
            sxwad_entry_t *e = SXDir_Index(&w->dir, &key);
            e->offset = offset; e->csize = csize; e->size = size;
        }
        MStr_AssignSub(&w->names_first[i], &key, 0, 0xFFFFFFFFu);
        if (key.res >= 16 && key.bx.ptr) free(key.bx.ptr);
        MSTR_INIT(&key);
        p = q;
    }
}

/* 1FC020: SXWad_Destruct - closes the entry and the file (waiting for the read ahead), frees the buffers, the
 * directory and the name list */
void SXWad_Destruct(sxwad_t *w)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    DWORD got;
    sxwad_node_t *it;
    if (w->open) {
        inflateEnd(&w->zs);
        w->ent_offset = 0; w->ent_csize = 0; w->ent_size = 0; w->out_pos = 0;
        w->open = 0;
    }
    if (w->file != INVALID_HANDLE_VALUE) {
        SXWad_WaitIO(w, &w->ovl, &got);
        CloseHandle(w->file);
        w->file = INVALID_HANDLE_VALUE;
        CloseHandle(w->ovl.hEvent);
    }
    if (w->buf0) free(w->buf0);
    if (w->buf1) free(w->buf1);
    SXDir_EraseRange(&w->dir, &it, w->dir.head->left, w->dir.head);
    if (w->dir.head) free(w->dir.head);
    w->dir.head = 0; w->dir.size = 0;
    if (w->names_first) {
        SXNames_Destroy(w->names_first, w->names_last);
        if (w->names_first) free(w->names_first);
    }
    w->names_first = 0; w->names_last = 0; w->names_end = 0;
}

/* 1FC160: SXWad_Fatal (eax = w) - a read failed: tell the owner (the disc is unreadable) and stop here for good */
void SXWad_Fatal(sxwad_t *w)
{
    if (w->fatal) {
        w->fatal(w->fatal_ctx, w->path);
        Sleep(1000);
    } else if (g_sxwad_fatal)
        g_sxwad_fatal(g_sxwad_fatal_ctx, w->path);
    for (;;) Sleep(1000);
}

/* 1FC1B0: SXWad_WaitIO (esi = w, edi = ov) - waits for an overlapped read (calling the wait callback every 2 ms
 * while it runs), gets its byte count and clears its event */
void SXWad_WaitIO(sxwad_t *w, OVERLAPPED *ov, DWORD *got)
{
    if (w->wait || g_sxwad_wait) {
        do {
            if (w->wait) w->wait(w->wait_ctx);
            else if (g_sxwad_wait) g_sxwad_wait(g_sxwad_wait_ctx);
        } while (WaitForSingleObject(ov->hEvent, 2) != 0);
    }
    if (!GetOverlappedResult(w->file, ov, got, 1)) SXWad_Fatal(w);
    ResetEvent(ov->hEvent);
}

/* 1FC230: SXWad_NextBuffer (eax = w) - the read-ahead buffer becomes the current one; the next 128 KB of the file
 * start loading into the other */
void SXWad_NextBuffer(sxwad_t *w)
{
    DWORD got;
    unsigned char *b;
    unsigned pos, len;
    SXWad_WaitIO(w, &w->ovl, &got);
    b = w->buf0; w->buf0 = w->buf1; w->buf1 = b;
    pos = w->buf1_pos; len = w->buf1_len;
    w->buf0_pos = pos;
    pos += len;
    w->buf1_pos = pos;
    w->ovl.Offset = pos;
    w->buf0_len = len;
    if (ReadFile(w->file, w->buf1, SXWAD_BUFSIZE, &got, &w->ovl)) {
        SetEvent(w->ovl.hEvent);
        return;
    }
    if (GetLastError() != ERROR_IO_PENDING) {
        w->buf1_len = 0;
        SetEvent(w->ovl.hEvent);
    }
}

/* 1FC2E0: SXWad_ReadAt (eax = w, ebx = pos) - drops both buffers and reads 128 KB at pos (waiting for it), with
 * the next 128 KB read ahead */
void SXWad_ReadAt(sxwad_t *w, unsigned pos)
{
    OVERLAPPED ov;
    DWORD got;
    HANDLE ev;
    SXWad_WaitIO(w, &w->ovl, &got);
    ov.Internal = 0; ov.InternalHigh = 0; ov.Offset = 0; ov.OffsetHigh = 0;
    w->buf0_pos = pos; w->buf0_len = SXWAD_BUFSIZE;
    w->buf1_pos = pos + SXWAD_BUFSIZE; w->buf1_len = SXWAD_BUFSIZE;
    ov.hEvent = 0;
    ev = CreateEventA(0, 1, 0, 0);
    ov.hEvent = ev;
    ov.Offset = pos;
    if (ReadFile(w->file, w->buf0, SXWAD_BUFSIZE, &got, &ov))
        SetEvent(ev);
    else if (GetLastError() != ERROR_IO_PENDING) {
        SXWad_Fatal(w);
        return;
    }
    w->ovl.Offset = pos + SXWAD_BUFSIZE;
    if (ReadFile(w->file, w->buf1, SXWAD_BUFSIZE, &got, &w->ovl))
        SetEvent(w->ovl.hEvent);
    else if (GetLastError() != ERROR_IO_PENDING) {
        w->buf1_len = 0;
        SetEvent(w->ovl.hEvent);
    }
    SXWad_WaitIO(w, &ov, &got);
    w->buf0_len = got;
    CloseHandle(ov.hEvent);
}

/* 1FC410: SXWad_Warning (esi = w) - printf to the archive's (or the default) print callback */
void SXWad_Warning(sxwad_t *w, const char *fmt, ...)
{
    char text[0x1000];
    va_list ap;
    if (!w->print && !g_sxwad_print) return;
    va_start(ap, fmt);
    vsprintf(text, fmt, ap);
    va_end(ap);
    if (w->print) w->print(w->print_ctx, text);
    else g_sxwad_print(g_sxwad_print_ctx, text);
}

/* 1FC4B0: SXWad_FixName (eax = src, ecx = dst) - an entry name as stored: lower case, '/' -> '\\' */
void SXWad_FixName(const char *src, char *dst)
{
    char c;
    for (c = *src; c; c = *++src, dst++) {
        if (c == '/') *dst = '\\';
        else *dst = (char)tolower(c);
    }
    *dst = 0;
}

/* looks name up (as SXWad_FixName stores it) */
static sxwad_node_t *find_name(sxwad_t *w, const char *name, char *fixed)
{
    msvc_string key;
    sxwad_node_t *it;
    unsigned n = 0;
    if (name != fixed) SXWad_FixName(name, fixed);
    MSTR_INIT(&key);
    while (fixed[n]) n++;
    MStr_AssignPtr(&key, fixed, n);
    SXDir_Find(&w->dir, &key, &it);
    if (key.res >= 16 && key.bx.ptr) free(key.bx.ptr);
    return it;
}

/* 1FC4F0: SXWad_Exists (edi = w) */
int SXWad_Exists(sxwad_t *w, const char *name)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    char fixed[260];
    if (w->file == INVALID_HANDLE_VALUE) return 0;
    return find_name(w, name, fixed) != w->dir.head;
}

/* 1FC5D0: SXWad_EntrySize (edi = w) - the uncompressed size of an entry, -1 if there is none */
unsigned SXWad_EntrySize(sxwad_t *w, const char *name)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    char fixed[260];
    sxwad_node_t *it;
    if (w->file != INVALID_HANDLE_VALUE) {
        it = find_name(w, name, fixed);
        if (it != w->dir.head) return it->val.size;
    }
    return 0xFFFFFFFFu;
}

/* 1FC6B0: SXWad_OpenEntry (edi = w) - closes the open entry and opens name for reading: points zlib at its data if
 * that is in the current buffer (or switches to the read-ahead buffer if it is there) */
int SXWad_OpenEntry(sxwad_t *w, const char *name)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    sxwad_node_t *it;
    unsigned off, b0, n;
    if (w->open) {
        inflateEnd(&w->zs);
        w->ent_offset = 0; w->ent_csize = 0; w->ent_size = 0; w->out_pos = 0;
        w->open = 0;
    }
    if (w->file == INVALID_HANDLE_VALUE) return 0;
    it = find_name(w, name, w->name);
    if (it == w->dir.head) return 0;
    w->ent_offset = it->val.offset;
    w->ent_csize = it->val.csize;
    w->ent_size = it->val.size;
    w->out_pos = 0;
    w->in_used = 0;
    if (w->ent_size == 0xFFFFFFFFu) {
        w->zs.next_in = 0; w->zs.avail_in = 0;
    } else {
        off = w->ent_offset;
        if (off < w->buf0_pos || off >= w->buf0_pos + w->buf0_len) {
            if (off >= w->buf1_pos && off < w->buf1_pos + w->buf1_len) SXWad_NextBuffer(w);
            else { w->zs.next_in = 0; w->zs.avail_in = 0; }
        }
        off = w->ent_offset; b0 = w->buf0_pos;
        if (off >= b0 && off < w->buf0_len + b0) {
            n = w->buf0_len - off + b0;
            if (n > w->ent_csize) n = w->ent_csize;
            w->zs.next_in = w->buf0 - b0 + off;
            w->zs.avail_in = n;
            w->in_used = n;
        }
    }
    w->zs.next_out = 0; w->zs.avail_out = 0;
    w->zs.zalloc = 0; w->zs.zfree = 0; w->zs.opaque = 0;
    w->open = w->ent_size != 0xFFFFFFFFu;
    if (w->open) {
        if (inflateInit_(&w->zs, "1.1.4", sizeof(sx_zstream_t)) == Z_OK) return 1;
        n = 0;
    } else
        n = 1;
    w->ent_offset = 0; w->ent_csize = 0; w->ent_size = 0; w->out_pos = 0;
    return n;
}

/* 1FC930: SXWad_CloseEntry (esi = w) */
void SXWad_CloseEntry(sxwad_t *w)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    if (w->open) {
        inflateEnd(&w->zs);
        w->ent_offset = 0; w->ent_csize = 0; w->ent_size = 0; w->out_pos = 0;
        w->open = 0;
    }
}

/* 1FC970: SXWad_Read (esi = w) - inflates up to len bytes of the open entry into buf, feeding zlib from the
 * buffers (reading on at the 2 KB sector of the next compressed byte when the current buffer is used up) */
unsigned SXWad_Read(sxwad_t *w, void *buf, unsigned len)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    int r;
    unsigned before;
    if (!w->open || !w->compressed) return 0;
    w->zs.next_out = buf;
    w->zs.avail_out = len;
    if (len) {
        do {
            if (w->zs.avail_in == 0) {
                unsigned want = ((w->in_used + w->ent_offset + 0x800) & ~0x7FFu) - 0x800;
                unsigned b0, used, off, n, lim;
                if (want >= w->buf1_pos && want < w->buf1_pos + w->buf1_len) SXWad_NextBuffer(w);
                else SXWad_ReadAt(w, want);
                b0 = w->buf0_pos; off = w->ent_offset; used = w->in_used;
                n = w->ent_csize - used;
                lim = b0 - off - used + SXWAD_BUFSIZE;
                if (n > lim) n = lim;
                w->zs.avail_in = n;
                w->zs.next_in = w->buf0 - b0 + off + used;
                w->in_used = w->buf0_len - off + b0;
            }
            before = w->zs.avail_out;
            r = inflate(&w->zs, Z_SYNC_FLUSH);
            w->out_pos += before - w->zs.avail_out;
            if (r == Z_STREAM_END) break;
            if (r != Z_OK) return 0;
        } while (w->zs.avail_out);
    }
    return len - w->zs.avail_out;
}

/* 1FCAB0: SXWad_Seek (ecx = w) - moves in the open entry: forward by inflating into a scratch buffer, backward by
 * reopening the entry (with a warning); returns the old position */
unsigned SXWad_Seek(sxwad_t *w, unsigned pos)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    unsigned old, cur, n;
    if (!w->open) return 0;
    old = w->out_pos;
    if (pos == old) return old;
    cur = old;
    if (pos > cur) {
        do {
            n = pos - cur;
            if (n > 0x1000) n = 0x1000;
            SXWad_Read(w, g_sxwad_skipbuf, n);
            cur = w->out_pos;
        } while (pos > cur);
        return old;
    }
    SXWad_Warning(w, "WARNING: SXWAD file is seeking backwards: %d -> %d - %s\n", old, pos, w->name);
    SXWad_CloseEntry(w);
    SXWad_OpenEntry(w, w->name);
    SXWad_Seek(w, pos);
    return old;
}

/* 1FCB50: SXWad_New (esi = out) */
sxwad_t **SXWad_New(sxwad_t **out)
{
    sxwad_t *w = malloc(sizeof(sxwad_t));
    *out = w ? SXWad_Construct(w) : 0;
    return out;
}

/* 1FCBB0: SXWad_NewOpen (esi = out) */
sxwad_t **SXWad_NewOpen(sxwad_t **out, const char *path)
{
    sxwad_t *w = malloc(sizeof(sxwad_t));
    *out = w ? SXWad_ConstructOpen(w, path) : 0;
    return out;
}

/* 1FCC20: SXWad_Delete (eax = pw) */
void SXWad_Delete(sxwad_t **pw)
{
    sxwad_t *w = *pw;
    if (w) {
        SXWad_Destruct(w);
        free(w);
    }
}

/* 1FCC40: SXWad_CloseEntryP (eax = pw) */
void SXWad_CloseEntryP(sxwad_t **pw)
{
    SXWad_CloseEntry(*pw);
}
