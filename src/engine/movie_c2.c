/* movie_c2.c - the videos in front of the game (.xmv files), played with the XMV library of the XDK and the video overlay of the graphics
 * chip.  XMVDecoder_*, D3D* and X* functions are external. */
#include "movie_c2.h"

/* 0C6BC0: Movie_Cleanup */
int Movie_Cleanup(void)
{
    int i;
    D3DDevice_EnableOverlay(FALSE);
    if (g_Movie.decoder) {
        XMVDecoder_CloseDecoder(g_Movie.decoder);
        g_Movie.decoder = NULL;
    }
    memset(&g_MovieFile.video, 0, sizeof g_MovieFile.video);
    memset(&g_MovieFile.audio, 0, sizeof g_MovieFile.audio);
    for (i = 0; i < 2; i++)
        if (g_Movie.textures[i]) {
            D3DResource_ReleaseInline(&g_Movie.textures[i]->resource);
            g_Movie.textures[i] = NULL;
        }
    if (g_MovieFile.packets.file) {
        free(g_MovieFile.packets.file);
        g_MovieFile.packets.file = NULL;
    }
    if (g_Movie.packetMemory) {
        XPhysicalFree(g_Movie.packetMemory);
        g_Movie.packetMemory = NULL;
    }
    return 0;
}

/* 0C6CB0: Movie_GetNextPacket - called by the decoder; the last packet stays valid until the next one is there */
int Movie_GetNextPacket(MoviePackets *self, void **packet, unsigned *size)
{
    unsigned bytes;
    byte *swap;
    if (!self) return E_FAIL_;
    bytes = self->fileSize - self->position;
    if (bytes > self->wanted) bytes = self->wanted;
    memcpy(self->next, self->file + self->position, bytes);
    self->position += bytes;
    swap = self->current;
    self->current = self->next;
    self->next = swap;
    *size = bytes;
    *packet = self->current;
    return 0;
}

/* 0C6D20: Movie_ReleasePacket */
int Movie_ReleasePacket(MoviePackets *self, int unused1, int unused2, unsigned nextSize)
{
    if (!self || nextSize > self->packetSize) return E_FAIL_;
    self->wanted = nextSize;
    return 0;
}

static D3DSurface *D3DTexture_GetSurfaceLevel0(D3DTexture *texture)
{
    void *bits;
    int a, b, formatWord, sizeWord;
    D3D_GetLevelInfo(texture, 0, 0, &bits, &a, &b, &formatWord, &sizeWord);
    return D3D_CreateLevelSurface(bits, texture, formatWord, sizeWord);
}

/* 0C6D40: Movie_GetFrame - the texture with the next picture, NULL: not yet */
D3DTexture *Movie_GetFrame(void)
{
    D3DSurface *surface = NULL;
    int result = XMV_NOFRAME;
    if (g_Movie.pending && D3DDevice_GetOverlayUpdateStatus()) {
        /* the overlay shows the new picture now: decode into the old one */
        g_Movie.target = g_Movie.visible;
        g_Movie.visible = g_Movie.pending;
        g_Movie.pending = NULL;
    }
    if (g_Movie.target) surface = D3DTexture_GetSurfaceLevel0(g_Movie.target);
    XMVDecoder_GetNextFrame(g_Movie.decoder, surface, &result, NULL);
    if (result == XMV_NOFRAME) Sleep_xb(10);
    else if (result == XMV_NEWFRAME) {
        g_Movie.pending = g_Movie.target;
        g_Movie.target = NULL;
    } else if (result == XMV_ENDOFFILE) g_Movie.ended = TRUE;
    if (surface) D3DResource_Release(surface);
    return result == XMV_NEWFRAME ? g_Movie.pending : NULL;
}

/* 0C6E40: Movie_LoadFile - 0, or an error code */
int Movie_LoadFile(const char *name, byte **data, unsigned *size)
{
    void *file;
    byte *buffer;
    OVERLAPPED overlapped;
    int bytes, bufferSize;
    if (!name || !data) return E_INVALIDARG_;
    *data = NULL;
    if (size) *size = 0;
    file = CreateFileA(name, GENERIC_READ_, 1, NULL, OPEN_EXISTING_, 0x60000000, NULL);
    if (file == INVALID_HANDLE_VALUE_) return E_FAIL_;
    bytes = GetFileSize(file, NULL);
    if (bytes == -1) {
        CloseHandle_xb(file);
        return E_FAIL_;
    }
    bufferSize = (unsigned)(bytes + 0x7FF) >> 11 << 11;     /* whole sectors */
    buffer = malloc(bufferSize);
    if (!buffer) {
        CloseHandle_xb(file);
        return E_OUTOFMEMORY_;
    }
    memset(&overlapped, 0, sizeof overlapped);
    if ((!ReadFile(file, buffer, bufferSize, NULL, &overlapped) && GetLastError() != ERROR_IO_PENDING)
        || !GetOverlappedResult(file, &overlapped, &bytes, TRUE)) {
        free(buffer);
        CloseHandle_xb(file);
        return GetLastError();
    }
    *data = buffer;
    if (size) *size = bytes;
    CloseHandle_xb(file);
    return 0;
}

static D3DTexture *CreateLinearTexture(int width, int height, int format)
{
    int formatWord, sizeWord, size = D3D_EncodeFormat(width, height, 1, 1, format, 0, FALSE, FALSE, &formatWord, &sizeWord);
    D3DTexture *texture = XMemAlloc(sizeof *texture, 0x64800000);
    void *data;
    if (!texture) return NULL;
    data = XMemAlloc(size, 0xB7800000);
    if (!data) {
        XMemFree(texture, 0x24800000);
        return NULL;
    }
    texture->resource.Common = 0x1040001;       /* reference count 1, a texture, made by D3D */
    texture->resource.Data = (unsigned)data & 0x0FFFFFFF;
    texture->Format = formatWord;
    texture->Size = sizeWord;
    texture->resource.Lock = 0;
    return texture;
}

/* does anybody press a button?  returns the last controller, -1: no */
static int Gamepads_FindPressed(void)
{
    int i, k, pressed = -1;
    for (i = 0; i < 4; i++) {
        if (g_Gamepads[i].wButtons) pressed = i;
        for (k = 0; k < 6; k++)                 /* not the triggers */
            if (g_Gamepads[i].bAnalogButtons[k] > 30) pressed = i;
    }
    return pressed;
}
/* one turn of the main loop without the game */
static void Movie_RunFrame(void)
{
    GL_BeginRendering();
    GLimp_LogNewFrame();
    g_pfnLauncher5EF674();                      /* GL_EndRendering */
    Controller_Update();
}

/* 0C6F70: Movie_PlayFromMemory - loads the whole file; the picture goes through the overlay
 * (idle: false while the game is still busy and the movie must not be skipped) */
void Movie_PlayFromMemory(const char *name, byte skippable, byte (*idle)(void))
{
    unsigned i, packetSize, firstSize;
    byte released = FALSE;
    int result;
    D3DDevice_EnableOverlay(TRUE);
    result = Movie_LoadFile(name, &g_MovieFile.packets.file, &g_MovieFile.packets.fileSize);
    if (result < 0) {
        if (GetFileAttributes_xb(name) != -1) DirtyDisc_ShowScreen();
        return;
    }
    if (g_MovieFile.packets.fileSize < 0x1000
        || XMVDecoder_CreateDecoderForPackets(4, g_MovieFile.packets.file, &g_MovieFile.packets, Movie_GetNextPacket, Movie_ReleasePacket, &g_Movie.decoder) < 0) {
        Movie_Cleanup();
        DirtyDisc_ShowScreen();
        return;
    }
    /* XMV file header: next packet size, this packet size, maximum packet size */
    firstSize = ((unsigned *)g_MovieFile.packets.file)[1];
    packetSize = ((unsigned *)g_MovieFile.packets.file)[2];
    if (firstSize > packetSize) {
        Movie_Cleanup();
        DirtyDisc_ShowScreen();
        return;
    }
    g_Movie.packetMemory = XPhysicalAlloc(packetSize * 2, -1, 0, 4);
    g_MovieFile.packets.packetSize = packetSize;
    g_MovieFile.packets.next = g_Movie.packetMemory;
    g_MovieFile.packets.current = g_Movie.packetMemory + packetSize;
    g_MovieFile.packets.position = 0;
    g_MovieFile.packets.wanted = firstSize;
    XMVDecoder_GetVideoDescriptor(g_Movie.decoder, &g_MovieFile.video);
    for (i = 0; i < g_MovieFile.video.audioStreamCount; i++) {
        XMVDecoder_GetAudioDescriptor(g_Movie.decoder, i, &g_MovieFile.audio);
        if (XMVDecoder_EnableAudioStream(g_Movie.decoder, i, 0, NULL, NULL) < 0) {
            Movie_Cleanup();
            return;
        }
    }
    for (i = 0; i < 2; i++) {
        g_Movie.textures[i] = NULL;
        g_Movie.textures[i] = CreateLinearTexture(g_MovieFile.video.width, g_MovieFile.video.height, D3DFMT_YUY2);
        if (!g_Movie.textures[i]) {
            Movie_Cleanup();
            return;
        }
    }
    g_Movie.visible = g_Movie.textures[0];
    g_Movie.target = g_Movie.textures[1];
    g_Movie.pending = NULL;
    g_Movie.ended = FALSE;
    D3D__RenderState[D3DRS_PRESENTATIONINTERVAL] = D3DPRESENT_INTERVAL_IMMEDIATE_ONE;
    do {
        D3DTexture *frame = Movie_GetFrame();
        if (frame) {
            const int source[4] = { 0, 0, g_MovieFile.video.width, g_MovieFile.video.height };
            static const int screen[4] = { 0, 0, 640, 480 };
            D3DDevice_UpdateOverlay(D3DTexture_GetSurfaceLevel0(frame), source, screen, FALSE, 0);
        }
        if (skippable && (!idle || idle())) {
            /* a button that is held from before does not count */
            if (Gamepads_FindPressed() < 0) released = TRUE;
            else if (released) break;
        }
        Movie_RunFrame();
    } while (!g_Movie.ended);
    D3D__RenderState[D3DRS_PRESENTATIONINTERVAL] = g_iPresentationInterval;
    Movie_Cleanup();
    IN_Commands(FALSE);
}

/* 0C7310: Movie_Thread */
unsigned Movie_Thread(void *decoder)
{
    if (decoder) XMVDecoder_Play(decoder, 0, NULL);
    return 0;
}

/* 0C7330: Movie_Play - a thread reads and shows the file; choosePad: who stops the movie plays the game.  false: there is no such file */
byte Movie_Play(const char *name, byte stopOnButton, byte choosePad)
{
    XMVDecoder *decoder = NULL;
    XMVVideoDescriptor video;
    void *thread;
    byte released = FALSE;
    if (XMVDecoder_CreateDecoderForFile(0, name, &decoder) < 0) {
        if (GetFileAttributes_xb(name) != -1) DirtyDisc_ShowScreen();
        return FALSE;
    }
    XMVDecoder_GetVideoDescriptor(decoder, &video);
    if (video.audioStreamCount) XMVDecoder_EnableAudioStream(decoder, 0, 0, NULL, NULL);
    thread = CreateThread_xb(NULL, 0, Movie_Thread, decoder, 0, NULL);
    while (WaitForSingleObject_xb(thread, 16)) {
        if (stopOnButton) {
            int pad = Gamepads_FindPressed();
            if (pad < 0) released = TRUE;
            else if (released) {
                if (choosePad) g_iActiveGamepad = pad;
                break;
            }
        }
        Movie_RunFrame();
    }
    XMVDecoder_TerminatePlayback(decoder);
    WaitForSingleObject_xb(thread, -1);
    CloseHandle_xb(thread);
    XMVDecoder_CloseDecoder(decoder);
    IN_Commands(FALSE);
    return TRUE;
}
