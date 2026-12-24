# XACT1 banks of Counter-Strike (Xbox): .xwb / .xsb

Read from the game's own files (Media\Sound.xsb/Wave.xwb, Media\sound\*.xsb/.xwb, the Media\Sound\HD* banks packed in
D:\CacheTree-<language>.SXWad) and checked against the XACT runtime linked into default.xbe (0x2F9140-0x303900).
Parsed by src/platform/vita/snd/snd_bank.c; tools/snd_host_test.c checks every bank of the sample disc.
All values little-endian.

## Where the banks are

- `SoundMgr_LoadBank(name, dvd)` / `SoundMgr_LoadStreamBank(name, dvd)` (105CA0 / 1055D0) load `<name>.xwb` + `<name>.xsb`:
  dvd = 1: `D:\media\sound\<name>.*`, else `D:\<name>.*`; dvd = 0: the cache `z:\media\sound\<name>.*` (the Xbox copies
  them there from `D:\CacheTree-<language>.SXWad`; on the Vita snd_vita.c extracts them from the SXWad on first use
  into ux0:data/csx/cache/media/sound/).
- Loaded by the game: HDWeapons, HDCounterStrike (memory); HDStreaming, HDTinnitus, HD<map> (streamed, cache);
  DVD<map> (streamed, disc); UIXDefault (Live UI). HD<map> banks have no .xsb (only waves); HDStreaming.xsb is absent
  from the sample CacheTree too (the entry has size 0xFFFFFFFF).
- SXWad: header `<u32 version, u32 count, u32 header size, u32 0>`, then per entry `<u32 size, u32 packed size,
  u32 offset, u32 name length>` + name padded to 4 bytes (`(len + 4) & ~3`); contents zlib-packed; size 0xFFFFFFFF =
  not in this file.

## Wave bank (.xwb), version 3

| off | size | |
|---|---|---|
| 0x00 | 4 | `WBND` |
| 0x04 | 4 | version = 3 |
| 0x08 | 8 | region 0: bank data (offset, length) = (0x28, 0x28) |
| 0x10 | 8 | region 1: entry table (offset, length = 0x18 * count) |
| 0x18 | 8 | region 2: entry names (64 bytes each, when bank flags bit 16), else (0, 0) |
| 0x20 | 8 | region 3: wave data (offset, length); waves are aligned to `alignment` in it |

Bank data (at region 0):

| off | size | |
|---|---|---|
| 0x00 | 4 | flags: bit 0 = streaming bank (read from the disc), bit 16 = entry names present |
| 0x04 | 4 | entry count |
| 0x08 | 16 | bank name (not terminated when 16 long) - sound banks refer to wave banks by this name |
| 0x18 | 4 | entry size (0x18) |
| 0x1C | 4 | entry name size (0x40) |
| 0x20 | 4 | alignment (4 in memory, 0x200 / 0x800 streamed) |
| 0x24 | 4 | 0 |

Entry (0x18 bytes):

| off | size | |
|---|---|---|
| 0x00 | 4 | flags: 2 on looping waves (loop cache), 0x10000 on Xbox ADPCM waves |
| 0x04 | 4 | format: bits 0-1 tag (0 PCM, 1 Xbox ADPCM), bits 2-4 channels, bits 5-30 sample rate, bit 31 PCM 16-bit (else 8-bit unsigned) |
| 0x08 | 4 | play region offset (bytes, in region 3) |
| 0x0C | 4 | play region length (bytes) |
| 0x10 | 4 | loop region start (bytes, relative to the play region) |
| 0x14 | 4 | loop region length (0: the whole play region loops when the sound loops) |

Formats seen: PCM 8-bit 11025/22050 Hz mono, PCM 16-bit 22050/44100/48000 Hz mono/stereo, Xbox ADPCM 22050/44100 Hz mono
and 48000 Hz stereo (the 4-channel ambience waves of DVD<map>.xwb, ~3 minutes each).

Xbox ADPCM: 36-byte blocks per channel, 64 frames per block. Per channel a 4-byte header (s16 first sample, u8 step index,
u8 0) then 32 bytes of 4-bit IMA codes, low nibble first. The header sample is frame 0, the next 63 codes are frames
1-63 (the 64th code is not used). Stereo: the two headers, then 4-byte chunks alternating left/right (8 frames each).
Frames = length / (36 * channels) * 64; the host test checks this against the decoded length of every wave and
compares decoded waves with ffmpeg's IMA decoder (tools/snd_adpcm_crosscheck.py: differences of a few LSB, rounding).

## Sound bank (.xsb), tool version 11

| off | size | |
|---|---|---|
| 0x00 | 4 | `SDBK` |
| 0x04 | 2 | version = 11 |
| 0x06 | 2 | CRC-16 of the rest |
| 0x08 | 4 | offset of the wave bank names (16 bytes each) |
| 0x0C | 4 | offset of the table after the 3D parameter sets (end of that table) |
| 0x10 | 4 | offset of the 3D parameter sets (0x28 bytes each) |
| 0x14 | 4 | offset of the variable (RPC) table |
| 0x18 | 2 | 0 |
| 0x1A | 2 | name hash table size |
| 0x1C | 2 | sound count |
| 0x1E | 2 | cue count |
| 0x20 | 2 | ? (0/1) |
| 0x22 | 2 | wave bank count |
| 0x24 | 4 | 0 |
| 0x28 | 16 | sound bank name |
| 0x38 | 0x14 * cues | cues |
| ... | 0x14 * sounds | sounds |

Cue (0x14 bytes): u16 flags (2FAFD5: bit 3 = the cue picks its sound from a table at +8 with the variable
"SoundVariation"; bit 0 = a new instance fails while one of the same instance group plays, else it replaces it (XACT 2FA113, set on
the end-of-round radio of HDCounterStrike); bit 1 = the same for the instances being prepared (only with a group:
none of the game's bit-1 cues in HDWeapons has one); docs/snd_audit.md), s16 sound index (-1: a cue without sound, silent), u32 offset of the name (friendly name,
e.g. `weapons\ak47-1`; names are not unique: the first one wins), s32 -1, u16, u16 next cue in the name's hash chain,
u32 0x07FFFFFF.

Sound (0x14 bytes):

| off | size | |
|---|---|---|
| 0x00 | 4 | flags & 8: s16 wave, s16 wave bank (index in the bank-name list); flags & 0x10: offset of a variation table; else offset of an event list |
| 0x04 | 2 | bits 0-8: attenuation in 16 mB steps (volume = -16 * v mB); bits 9-15: reverb send attenuation (-50 mB steps) |
| 0x06 | 2 | pitch, s16, 1/4096 octave (added to the wave's rate pitch) |
| 0x08 | 1 | number of events |
| 0x09 | 1 | instance group (0xFF: none): a new sound of the group replaces the playing one |
| 0x0A | 1 | category (0 FX, 1 voice, 2 ambience, 3/4 music, 0xFF none) - volumes per category from the game |
| 0x0B | 1 | flags: 1 = 3D (positional), 2 = (XACT: headroom 0), 4 = filter (params at 0x10), 8 = simple, 0x10 = variation table |
| 0x0C | 2 | index of the 3D parameter set |
| 0x0E | 1 | priority |
| 0x0F | 1 | attenuation of a second mix bin (-256 mB steps) |
| 0x10 | 4 | filter parameters (flags & 4): u16 frequency, u16 (>> 3 frequency, & 7 Q) |

Event list (sound offset): u8 count, u24 offset of the events. Each event (XACT 2FFB00..): u32 type (low byte) and
start time (upper 24 bits), u8 size of the data after the 8-byte head, u8 sub-flags, s16 loop count (0 once, -1 for
ever), then `size` bytes.  Types 0-3 play a wave (the first event of type 0/1 starts the sound, 2FEF8F -> 3000E8),
4/5/7 are volume/pitch ramps (u16 steps at +6, s16 from/to at +8/+10, u24 duration at +12), 0x0E a marker, 6 / 0x0C /
0x0D stop and loop controls (2FFF7A).  The game's banks use:

- type 0, play wave: s16 wave, s16 bank (sub-flags & 4: u32 offset of a variation table instead).
- type 1, play wave with variation: as type 0, then s16 low, s16 high: taken as a random pitch offset in [low, high]
  (1/4096 octave; values like -341..170 = -1..+0.5 semitone), then 8 more bytes (bytes 0x14-0x17: 0 / 0x3D00 / 0xE700).
  Not confirmed in the code: the play-wave path (3000E8) reads only +5, +6, +8 and +10 of the event; where XACT applies
  +0xC..+0x17 was not found.
- type 0x10: mix bin routing (size/4 × {u8 bin, u8 0, s16 level mB}; bins 0 front left, 1 front right, 2 centre,
  3 LFE, 4/5 back, 10 the I3DL2 reverb send).  The 4-channel ambience routes its stereo wave to bins 0/1, debris to
  3 and 10.  snd_bank.c folds it to stereo for 2D sounds (centre and back at -3 dB, LFE at -6 dB, reverb send dropped).
- type 5 (once, in HDWeapons): not played.

Variation table (2FAB2D): u32 header: bits 0-12 count, 13-16 mode, 17-29 the entry played last (XACT keeps it in the
bank image), bit 30 keep the last; then 8-byte entries s16 wave, s16 bank, u16 from, u16 to.  Modes: 0 weighted random
(a number in 0..9999 within [from, to]) avoiding the last entry, 2 weighted random without repeats until all played
(a bitmap after the entries), 4 weighted random, 1 in order, 5 uniform random, 3 chosen by a variable's value in
[from, to].  The game's tables use modes 1 (doors) and 5 (the bots' radio voices).

3D parameter set (0x28 bytes): u16 cone inside angle, u16 cone outside angle, s16 cone outside volume, u16 0,
f32 min distance, f32 max distance, f32 distance factor, f32 rolloff factor, f32 doppler factor, u8 0,
u8 rolloff curve point count (0 = none; 1 is a curve), u8[10] curve points (gain * 255; point k at min + (k + 1) * (max - min) / n, an implicit 1.0 at min - DirectSound 24811D, docs/snd_audit.md).
The XACT runtime passes them to IDirectSound3DBuffer (SetConeAngles, SetConeOutsideVolume, SetMinDistance,
SetMaxDistance, SetDistanceFactor, SetRolloffFactor, SetDopplerFactor, SetRolloffCurve), see 301841.

Volumes and pitch (XACT runtime 2FF6E2 / 2FF7xx): volume = sound attenuation + category volume (+ the global 0xFF
category), clamped to -10000..0 mB; pitch = sound pitch + variation + the wave's rate pitch (4096 * log2(rate / 48000)),
clamped to -0x7FFF..0x1FFF.

## The game's side (0x103800-0x107900, native in src/platform/vita/snd/snd_game.c)

- Category volume from the menus (106D30): 0 -> -6400 mB, else -1600 + 16 * v mB (v = 0..100).
  Profile bytes 0x22 / 0x24 / 0x26 / 0x23 = categories 0 / 1 / 2 / 3.
- Deafness (104370, 104450, 1045B0): after a close explosion or flash bang the hearing value h falls to 0 within a second
  and comes back over sound_deaftime (31) * strength seconds; while h <= 1 every 3D sound goes through a low-pass at
  8000 - (1 - h) * 7772 Hz, the ambience category is scaled by h and the "tinnitus_ring" cue gets the XACT variable TinnitusVolume = h.
  The bank's variable table (header offset 0x14: name, then s16 volume at 0 and (u16 x * 65535, s16 mB) points) maps
  it to the ring's volume: HDTinnitus.xsb 0 -> -2099, 0.184 -> -2361, 0.41 -> -4145, 1 -> -6400 mB (snd_game.c uses
  these points; it does not parse variable tables).
- 3D cues are played on DirectSound 3D buffers placed at the sound's origin (positions in game units); the listener is
  set from the view (forward at 0x304, up with z negated at 0x310 of the sound manager).

## Variable (RPC) table (header offset 0x14)

Records of 0x18 bytes: s16 sound index, u8 0, u8 1, u32 offset of the curve, char name[16] (the curve follows the
record).  Curve: u32 0 (volume), then points u16 x (0..0xFFFF = variable value 0..1), s16 volume mB, the last at
x = 0xFFFF.  The game's banks have one: TinnitusVolume on the tinnitus_ring sound (HDTinnitus.xsb: 0 -> -2099,
0.184 -> -2361, 0.41 -> -4145, 1 -> -6400 mB).  snd_bank.c: xsb_variable_curve / xsb_curve_gain.

## Reverb (I3DL2)

The xbe holds the 24 I3DL2 environment presets with names at 0x37B288 (Default, Generic, Padded Cell ... Underwater;
13 dwords each: name, lRoom, lRoomHF, flRoomRolloffFactor, flDecayTime, flDecayHFRatio, lReflections, flReflectionsDelay,
lReverb, flReverbDelay, flDiffusion, flDensity, flHFReference), but no code refers to the table, and the engine only
stores the map's room type in the room_type cvar (CL_ParseRoomType 030FB0) without passing it to XACT.  Sounds carry a
reverb send (byte 0x0F, bin 10), but nothing in the game sets a room: the port mixes no reverb.

## Soundtrack

d:\media\sound\soundtrack\ holds downed_intro.wma (83.5 s) and launcherloop.wma (45.5 s): ASF, WMAv2 (0x0161),
44.1 kHz stereo, 128 kbit/s.  The xbe lists one built-in soundtrack, "CSX launcher track" with that directory
(0x37B278); XACT streams it behind the soundtrack.xsb cue "Cue1" (music category 3, wave bank "sample").
