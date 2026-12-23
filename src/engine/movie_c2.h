#ifndef MOVIE_C2_H
#define MOVIE_C2_H
/* movie_c2.h - the .xmv player */
#include "../ui/ingame_c2.h"
#include "d3d_types_c2.h"
#include "gl_frame_c2.h"
/* XMV library of the XDK: external */
typedef struct XMVDecoder_s XMVDecoder;
typedef struct { unsigned width, height, framesPerSecond, audioStreamCount; } XMVVideoDescriptor;
typedef struct { int waveFormat, channelCount, samplesPerSecond, bitsPerSample, m_x10; } XMVAudioDescriptor;
enum { XMV_NOFRAME, XMV_NEWFRAME, XMV_ENDOFFILE };
/* packets for the decoder come out of the file in memory; two buffers take turns */
typedef struct {
    unsigned packetSize;                        /* largest packet */
    byte *current, *next;
    byte *file;
    unsigned fileSize, position;
    unsigned wanted;                            /* size of the next packet */
} MoviePackets;
typedef int (*XMVGetNextPacket)(MoviePackets *context, void **packet, unsigned *size);
typedef int (*XMVReleasePacket)(MoviePackets *context, int unused1, int unused2, unsigned nextSize);
int XMVDecoder_CreateDecoderForFile(int flags, const char *name, XMVDecoder **decoder);
int XMVDecoder_CreateDecoderForPackets(int flags, const void *header, MoviePackets *context, XMVGetNextPacket getNext, XMVReleasePacket release, XMVDecoder **decoder);
void XMVDecoder_CloseDecoder(XMVDecoder *self);
void XMVDecoder_GetVideoDescriptor(XMVDecoder *self, XMVVideoDescriptor *result);
void XMVDecoder_GetAudioDescriptor(XMVDecoder *self, int stream, XMVAudioDescriptor *result);
int XMVDecoder_EnableAudioStream(XMVDecoder *self, int stream, int flags, const void *mixBins, void **directSoundStream);
int XMVDecoder_Play(XMVDecoder *self, int flags, const int *rect);
void XMVDecoder_TerminatePlayback(XMVDecoder *self);
int XMVDecoder_GetNextFrame(XMVDecoder *self, D3DSurface *surface, int *result, unsigned *time);

typedef struct {
    XMVDecoder *decoder;
    D3DTexture *textures[2];
    D3DTexture *visible, *target, *pending;     /* in the overlay; to decode into; on its way to the overlay */
    byte *packetMemory;
    byte ended;
} Movie;
GLOBAL(Movie, g_Movie);                         /* 5522EC */
typedef struct { XMVVideoDescriptor video; MoviePackets packets; XMVAudioDescriptor audio; } MovieFile;
GLOBAL(MovieFile, g_MovieFile);                 /* 526CF0 */
_Static_assert(sizeof(MovieFile) == 0x40 && __builtin_offsetof(Movie, packetMemory) == 0x18, "movie");

/* XAPI */
typedef struct { int Internal, InternalHigh, Offset, OffsetHigh; void *hEvent; } OVERLAPPED;
enum { E_FAIL_ = (int)0x80004005, E_INVALIDARG_ = (int)0x80070057, E_OUTOFMEMORY_ = (int)0x8007000E, ERROR_IO_PENDING = 997, GENERIC_READ_ = (int)0x80000000 };
void *CreateFileA(const char *name, unsigned access, int share, void *security, int creation, int flags, void *template);
int GetFileSize(void *file, int *high);
int ReadFile(void *file, void *buffer, int size, int *read, OVERLAPPED *overlapped);
int GetOverlappedResult(void *file, OVERLAPPED *overlapped, int *bytes, int wait);
int GetLastError(void);
int CloseHandle_xb(void *handle);
int GetFileAttributes_xb(const char *name);
void Sleep_xb(int milliseconds);
int WaitForSingleObject_xb(void *handle, int milliseconds);
typedef unsigned (*ThreadFunction)(void *parameter);
void *CreateThread_xb(void *security, int stackSize, ThreadFunction start, void *parameter, int flags, unsigned *threadId);
void *XPhysicalAlloc(unsigned size, int address, int alignment, int protect);
void XPhysicalFree(void *memory);
void DirtyDisc_ShowScreen(void);                /* does not return: the console restarts */
void Controller_Update(void);
#endif
