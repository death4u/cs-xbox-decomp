/* sequence_w4.h - scripted sequences (.seq files), as hlsdk common/Sequence.h */
#ifndef SEQUENCE_W4_H
#define SEQUENCE_W4_H
typedef unsigned char byte;
typedef int qboolean;
typedef struct client_textmessage_s {
    int effect;
    byte r1, g1, b1, a1, r2, g2, b2, a2;
    float x, y, fadein, fadeout, holdtime, fxtime;
    const char *pName, *pMessage;
} client_textmessage_t;
enum {
    SEQUENCE_MODIFIER_EFFECT_BIT = 1 << 1, SEQUENCE_MODIFIER_POSITION_BIT = 1 << 2, SEQUENCE_MODIFIER_COLOR_BIT = 1 << 3,
    SEQUENCE_MODIFIER_COLOR2_BIT = 1 << 4, SEQUENCE_MODIFIER_FADEIN_BIT = 1 << 5, SEQUENCE_MODIFIER_FADEOUT_BIT = 1 << 6,
    SEQUENCE_MODIFIER_HOLDTIME_BIT = 1 << 7, SEQUENCE_MODIFIER_FXTIME_BIT = 1 << 8, SEQUENCE_MODIFIER_SPEAKER_BIT = 1 << 9,
    SEQUENCE_MODIFIER_LISTENER_BIT = 1 << 10, SEQUENCE_MODIFIER_TEXTCHANNEL_BIT = 1 << 11,
};
typedef enum {
    SEQUENCE_COMMAND_ERROR = -1, SEQUENCE_COMMAND_PAUSE = 0, SEQUENCE_COMMAND_FIRETARGETS, SEQUENCE_COMMAND_KILLTARGETS,
    SEQUENCE_COMMAND_TEXT, SEQUENCE_COMMAND_SOUND, SEQUENCE_COMMAND_GOSUB, SEQUENCE_COMMAND_SENTENCE,
    SEQUENCE_COMMAND_REPEAT, SEQUENCE_COMMAND_SETDEFAULTS, SEQUENCE_COMMAND_MODIFIER, SEQUENCE_COMMAND_POSTMODIFIER,
    SEQUENCE_COMMAND_NOOP, SEQUENCE_MODIFIER_EFFECT, SEQUENCE_MODIFIER_POSITION, SEQUENCE_MODIFIER_COLOR,
    SEQUENCE_MODIFIER_COLOR2, SEQUENCE_MODIFIER_FADEIN, SEQUENCE_MODIFIER_FADEOUT, SEQUENCE_MODIFIER_HOLDTIME,
    SEQUENCE_MODIFIER_FXTIME, SEQUENCE_MODIFIER_SPEAKER, SEQUENCE_MODIFIER_LISTENER, SEQUENCE_MODIFIER_TEXTCHANNEL,
} sequenceCommandEnum_e;
typedef enum { SEQUENCE_TYPE_COMMAND, SEQUENCE_TYPE_MODIFIER } sequenceCommandType_e;
typedef struct { sequenceCommandEnum_e commandEnum; const char *commandName; sequenceCommandType_e commandType; } sequenceCommandMapping_s;
typedef struct sequenceCommandLine_ sequenceCommandLine_s;
struct sequenceCommandLine_ {               /* 0x5C */
    int commandType;
    client_textmessage_t clientMessage;     /* +04 */
    char *speakerName, *listenerName, *soundFileName, *sentenceName, *fireTargetNames, *killTargetNames; /* +3C */
    float delay;                            /* +54 */
    int repeatCount, textChannel, modifierBitField;
    sequenceCommandLine_s *nextCommandLine; /* +64? see Sequence_* users */
};
typedef struct sequenceEntry_ sequenceEntry_s;
struct sequenceEntry_ { char *fileName, *entryName; sequenceCommandLine_s *firstCommand; sequenceEntry_s *nextEntry; qboolean isGlobal; };
typedef struct sentenceEntry_ sentenceEntry_s;
struct sentenceEntry_ { char *data; sentenceEntry_s *nextEntry; qboolean isGlobal; unsigned int index; };
typedef struct sentenceGroupEntry_ sentenceGroupEntry_s;
struct sentenceGroupEntry_ { char *groupName; unsigned int numSentences; sentenceEntry_s *firstSentence; sentenceGroupEntry_s *nextEntry; };
#endif
