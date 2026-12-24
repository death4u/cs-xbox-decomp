# XMV movies (Media\Videos\*.xmv)

Container: see the header comment of src/platform/vita/xmv/xmv_core.c (packets chained by size, the first one holds the
file header; per packet a video part with N frames and per audio track a part cut into N slices).  The samples:

| file | video | audio | frames / length |
|---|---|---|---|
| ESRB.xmv | WMV2 640x480 | PCM 16-bit stereo 32 kHz | 56 frames, 4.97 s |
| MGS_Logo.xmv | WMV2 320x240 | PCM 16-bit stereo 44.1 kHz | 299 frames, 10.0 s |
| Valve_Logo.xmv | WMV2 640x480 | PCM 16-bit stereo 32 kHz | 156 frames, 9.0 s |

(The header's duration field is twice the real length in all three.)  WMV2 frames: 32-bit words stored
little-endian (swap for the decoder), the codec's 4 extradata bytes in the first packet in XMV's bit order (moved to
WMV2's).  Xbox ADPCM audio (format 0x69, 36-byte blocks) is decoded too; 5.1 ADPCM (three tracks) plays only track 0.

Player (src/platform/vita/xmv/xmv_vita.c): the XDK API movie_c2.c calls.  GetNextFrame writes a picture into the game's
YUY2 surface when its time has come (clock: the audio the mixer has played; wall clock without audio), the game shows
it through D3DDevice_UpdateOverlay; Play (AttractMovie, Credits) paces itself on the game's movie thread and its newest
picture is drawn by the main thread at the next D3DDevice_Swap (g_plat_overlay_hook in gxm_d3d.c).  Skipping is the
game's own button logic (movie_c2.c).  Check: tools/xmv_host_test.c decodes the samples: luma identical to ffmpeg's
decode in every frame, chroma within the 4:2:0 -> 4:2:2 upsampling difference, audio sample-exact.
