/* animation_c2.c - studio model sequences and the server's bone set-up (decompiled from default.xbe; ReGameDLL animation.cpp) */
#include "animation_c2.h"

GLOBAL(float, slerp_omega);                       /* 527D00 */
GLOBAL(float, slerp_sclq);                        /* 527D04 */
GLOBAL(float, slerp_cosom);                       /* 527D0C */
GLOBAL(float, slerp_sinom);                       /* 527D10 */
GLOBAL(float, slerp_sclp);                        /* 527D18 */
GLOBAL(matrix3x4_t *, g_pRotationMatrix);         /* 527D14 */
GLOBAL(matrix3x4_t *, g_pBoneTransform);          /* 527CFC */
#ifdef PLATFORM_VITA                 /* the server thread's own copies (src/common/plat_svt_split.h, docs/server_thread.md 10) */
#include "plat_svt_split.h"
SVT_SPLIT_DEFINE(g_pRotationMatrix);
SVT_SPLIT_DEFINE(g_pBoneTransform);
#define g_pRotationMatrix SVT_SEL(g_pRotationMatrix)
#define g_pBoneTransform SVT_SEL(g_pBoneTransform)
#endif
GLOBAL(void *, svBlending[2]);                    /* 37C630: version, SV_StudioSetupBones */
GLOBAL(vec3_t, bonepos[MAXSTUDIOBONES]);  GLOBAL(vec4_t, boneq[MAXSTUDIOBONES]);      /* 5CEFC8, 5CF5C8 */
GLOBAL(vec3_t, bonepos2[MAXSTUDIOBONES]); GLOBAL(vec4_t, boneq2[MAXSTUDIOBONES]);     /* 5CE1C8, 5CE7C8 */
GLOBAL(vec3_t, bonepos3[MAXSTUDIOBONES]); GLOBAL(vec4_t, boneq3[MAXSTUDIOBONES]);     /* 5CD3C8, 5CD9C8 */
GLOBAL(vec3_t, bonepos4[MAXSTUDIOBONES]); GLOBAL(vec4_t, boneq4[MAXSTUDIOBONES]);     /* 5CC5C8, 5CCBC8 */
#ifdef PLATFORM_VITA                 /* the server thread's own copies: GlowBlend's studio traces on the screen run this too */
#include "plat_svt_split.h"
SVT_SPLIT_DEFINE(g_pstudiohdr);
SVT_SPLIT_DEFINE(slerp_omega);
SVT_SPLIT_DEFINE(slerp_sclq);
SVT_SPLIT_DEFINE(slerp_cosom);
SVT_SPLIT_DEFINE(slerp_sinom);
SVT_SPLIT_DEFINE(slerp_sclp);
SVT_SPLIT_DEFINE(bonepos);
SVT_SPLIT_DEFINE(boneq);
SVT_SPLIT_DEFINE(bonepos2);
SVT_SPLIT_DEFINE(boneq2);
SVT_SPLIT_DEFINE(bonepos3);
SVT_SPLIT_DEFINE(boneq3);
SVT_SPLIT_DEFINE(bonepos4);
SVT_SPLIT_DEFINE(boneq4);
#define g_pstudiohdr SVT_SEL(g_pstudiohdr)
#define slerp_omega SVT_SEL(slerp_omega)
#define slerp_sclq SVT_SEL(slerp_sclq)
#define slerp_cosom SVT_SEL(slerp_cosom)
#define slerp_sinom SVT_SEL(slerp_sinom)
#define slerp_sclp SVT_SEL(slerp_sclp)
#define bonepos SVT_SEL(bonepos)
#define boneq SVT_SEL(boneq)
#define bonepos2 SVT_SEL(bonepos2)
#define boneq2 SVT_SEL(boneq2)
#define bonepos3 SVT_SEL(bonepos3)
#define boneq3 SVT_SEL(boneq3)
#define bonepos4 SVT_SEL(bonepos4)
#define boneq4 SVT_SEL(boneq4)
#endif

#define NUM_BLENDING 9
#define ANIM_SWIM_1 8
#define ANIM_SWIM_2 9
#define ANIM_FIRST_DEATH_SEQUENCE 85

static inline mstudioseqdesc_t *Sequence(studiohdr_t *hdr, int sequence) { return (mstudioseqdesc_t *)((byte *)hdr + hdr->seqindex) + sequence; }

/* p2 (docs/server_cpu_p2.md): the sequence lookups of a model, cached (Vita only; the test build runs the scans).
 * A model is identified by its header's address, name, length, numseq and seqindex: the studio data is not changed
 * after it is loaded, and a model's name is its file. Each thread that runs the game DLL (the server thread, the
 * main thread when the server runs serially) has its own cache, so nothing is shared.
 *  - LookupActivity: the indices of the sequences with that activity, in order. The weighted draw then runs over just
 *    those, with the same weights and the same pfnRandomLong calls in the same order as the full scan (a sequence of
 *    another activity changes nothing in the scan).
 *  - LookupSequence: the first index whose label stricmp-matches, keyed on the exact label string (the result depends
 *    only on the label's characters). */
#ifdef PLATFORM_VITA
#include <string.h>
#include <stdint.h>
typedef uint32_t __attribute__((aligned(1))) u32_unaligned;
typedef struct { const studiohdr_t *hdr; int length, numseq, seqindex; uint32_t name[16]; } seqmodel_id_t;
#define ACT_CACHE 64
#define ACT_MAXSEQ 24
typedef struct { seqmodel_id_t id; int activity, n; short seq[ACT_MAXSEQ]; } act_entry_t;
#define SEQ_CACHE 256
typedef struct { seqmodel_id_t id; unsigned hash; int result; char label[32]; } seq_entry_t;
typedef struct { act_entry_t act[ACT_CACHE]; seq_entry_t seq[SEQ_CACHE]; unsigned char act_last[ACT_CACHE / 2], seq_last[SEQ_CACHE / 2]; } seq_cache_t;
static seq_cache_t s_seqcache[2];               /* [1]: the server thread, [0]: any other thread */
static inline seq_cache_t *SeqCache(void) { return &s_seqcache[SVT_ON_SERVER() ? 1 : 0]; }
static inline int SameModel(const seqmodel_id_t *id, const studiohdr_t *hdr)
{
    if (id->hdr != hdr || id->length != hdr->length || id->numseq != hdr->numseq || id->seqindex != hdr->seqindex) return 0;
    const u32_unaligned *n = (const u32_unaligned *)hdr->name;     /* single LDRs: no LDRD/LDM on a possibly unaligned header */
    for (int i = 0; i < 16; i++) if (id->name[i] != n[i]) return 0;
    return 1;
}
static inline void SetModel(seqmodel_id_t *id, const studiohdr_t *hdr)
{
    id->hdr = hdr; id->length = hdr->length; id->numseq = hdr->numseq; id->seqindex = hdr->seqindex;
    memcpy(id->name, hdr->name, 64);
}
static inline unsigned SeqHash(const void *hdr, unsigned k) { unsigned h = (unsigned)(uintptr_t)hdr * 0x9E3779B1u ^ k * 0x85EBCA77u; return h ^ (h >> 15); }
#endif

/* 1316E0: LookupActivity (a random sequence of the activity, by weight) */
int LookupActivity(void *pmodel, int activity)
{
    studiohdr_t *hdr = pmodel;
    if (!hdr) return 0;
    mstudioseqdesc_t *seqdesc = Sequence(hdr, 0);
    int weighttotal = 0, seq = -1;
#ifdef PLATFORM_VITA
    /* two ways: the slot of the hash and its neighbour; a miss replaces the one not used last */
    seq_cache_t *sc = SeqCache(); unsigned slot = SeqHash(hdr, (unsigned)activity) % ACT_CACHE;
    act_entry_t *c = &sc->act[slot];
    if (!(c->activity == activity && SameModel(&c->id, hdr))) {
        act_entry_t *c2 = &sc->act[slot ^ 1];
        if (c2->activity == activity && SameModel(&c2->id, hdr)) { c = c2; sc->act_last[slot >> 1] = (unsigned char)(slot ^ 1); goto act_hit; }
        if (sc->act_last[slot >> 1] == (unsigned char)slot) c = c2;
        sc->act_last[slot >> 1] = (unsigned char)(c - sc->act);
        int n = 0;
        for (int i = 0; i < hdr->numseq && n <= ACT_MAXSEQ; i++)
            if (seqdesc[i].activity == activity) { if (n < ACT_MAXSEQ) c->seq[n] = (short)i; n++; }
        if (n > ACT_MAXSEQ || hdr->numseq > 32767) { c->id.hdr = 0; goto scan; }   /* too many: not cached */
        SetModel(&c->id, hdr); c->activity = activity; c->n = n;
    } else sc->act_last[slot >> 1] = (unsigned char)slot;
act_hit:
    for (int k = 0; k < c->n; k++) {
        int i = c->seq[k];
        weighttotal += seqdesc[i].actweight;
        if (!weighttotal || g_engfuncs.pfnRandomLong(0, weighttotal - 1) < seqdesc[i].actweight) seq = i;
    }
    return seq;
scan:
#endif
    for (int i = 0; i < hdr->numseq; i++) {
        if (seqdesc[i].activity != activity) continue;
        weighttotal += seqdesc[i].actweight;
        if (!weighttotal || g_engfuncs.pfnRandomLong(0, weighttotal - 1) < seqdesc[i].actweight) seq = i;
    }
    return seq;
}

/* 131750: LookupSequence */
int LookupSequence(void *pmodel, const char *label)
{
    studiohdr_t *hdr = pmodel;
    if (!hdr) return 0;
    mstudioseqdesc_t *seqdesc = Sequence(hdr, 0);
#ifdef PLATFORM_VITA
    unsigned h = 5381; size_t len = 0;
    for (const char *q = label; *q; q++, len++) h = h * 33 + (unsigned char)*q;
    seq_cache_t *sc = SeqCache(); unsigned slot = SeqHash(hdr, h) % SEQ_CACHE;
    seq_entry_t *c = 0;
    if (len < sizeof sc->seq[0].label) {
        for (int w = 0; w < 2; w++) {
            seq_entry_t *e = &sc->seq[slot ^ w];
            if (e->hash == h && SameModel(&e->id, hdr) && strcmp(e->label, label) == 0) { sc->seq_last[slot >> 1] = (unsigned char)(slot ^ w); return e->result; }
        }
        c = &sc->seq[sc->seq_last[slot >> 1] == (unsigned char)slot ? slot ^ 1 : slot];
        sc->seq_last[slot >> 1] = (unsigned char)(c - sc->seq);
    }
    int r = -1;
    for (int i = 0; i < hdr->numseq; i++) if (stricmp(seqdesc[i].label, label) == 0) { r = i; break; }
    if (c) { SetModel(&c->id, hdr); memcpy(c->label, label, len + 1); c->result = r; c->hash = h; }
    return r;
#else
    for (int i = 0; i < hdr->numseq; i++) if (stricmp(seqdesc[i].label, label) == 0) return i;
    return -1;
#endif
}

/* 1317B0: GetSequenceInfo */
void GetSequenceInfo(void *pmodel, entvars_t *pev, float *pflFrameRate, float *pflGroundSpeed)
{
    studiohdr_t *hdr = pmodel;
    if (!hdr) return;
    if (pev->sequence >= hdr->numseq) {
        *pflFrameRate = 0;
        *pflGroundSpeed = 0;
        return;
    }
    mstudioseqdesc_t *seqdesc = Sequence(hdr, pev->sequence);
    if (seqdesc->numframes > 1) {
        *pflFrameRate = (xreal)256 * seqdesc->fps / (seqdesc->numframes - 1);
        const float *v = seqdesc->linearmovement;
        xreal speed = sqrt((xreal)v[0] * v[0] + (xreal)v[1] * v[1] + (xreal)v[2] * v[2]);
        *pflGroundSpeed = speed * seqdesc->fps / (seqdesc->numframes - 1);
    } else {
        *pflFrameRate = 256;
        *pflGroundSpeed = 0;
    }
}

/* 131850: GetAnimationEvent (the next server event between two frames; returns where to go on, 0 at the end) */
int GetAnimationEvent(void *pmodel, entvars_t *pev, MonsterEvent_t *pMonsterEvent, float flStart, float flEnd, int index)
{
    studiohdr_t *hdr = pmodel;
    if (!hdr || pev->sequence >= hdr->numseq || !pMonsterEvent) return 0;
    mstudioseqdesc_t *seqdesc = Sequence(hdr, pev->sequence);
    mstudioevent_t *event = (mstudioevent_t *)((byte *)hdr + seqdesc->eventindex);
    if (seqdesc->numevents == 0 || index > seqdesc->numevents) return 0;

    if (seqdesc->numframes > 1) {
        flStart = FloatStore((xreal)flStart * (seqdesc->numframes - 1) / 256.0);
        flEnd = FloatStore((xreal)flEnd * (seqdesc->numframes - 1) / 256.0);
    } else {
        flStart = 0;
        flEnd = 1;
    }
    for (; index < seqdesc->numevents; index++) {
        if (event[index].event >= EVENT_CLIENT) continue;
        xreal frame = event[index].frame;
        if ((frame >= flStart && frame < flEnd) ||
            (seqdesc->flags & STUDIO_LOOPING && flEnd >= seqdesc->numframes - 1 && frame < (xreal)flEnd - seqdesc->numframes + 1)) {
            pMonsterEvent->event = event[index].event;
            pMonsterEvent->options = event[index].options;
            return index + 1;
        }
    }
    return 0;
}

/* 1319B0: SetController */
float SetController(void *pmodel, entvars_t *pev, int iController, float flValue)
{
    studiohdr_t *hdr = pmodel;
    if (!hdr) return flValue;
    mstudiobonecontroller_t *ctl = (mstudiobonecontroller_t *)((byte *)hdr + hdr->bonecontrollerindex);
    int i;
    for (i = 0; i < hdr->numbonecontrollers; i++, ctl++) if (ctl->index == iController) break;
    if (i >= hdr->numbonecontrollers) return flValue;

    xreal value = flValue;
    if (ctl->type & (STUDIO_XR | STUDIO_YR | STUDIO_ZR)) {
        if (ctl->end < ctl->start) value = -value;              /* invert when the range is swapped */
        if (ctl->end <= ctl->start + 359.0) {                   /* does the controller not wrap? */
            xreal middle = ((xreal)ctl->end + ctl->start) * 0.5;
            if (value > middle + 180) value -= 360;
            if (value < middle - 180) value += 360;
        } else {
            if (value > 360) value -= (int)(value / 360.0) * 360.0;
            else if (value < 0) value += (int)(value / -360.0 + 1) * 360.0;
        }
    }
    int setting = (int)((value - ctl->start) * 255 / ((xreal)ctl->end - ctl->start));
    if (setting < 0) setting = 0;
    if (setting > 255) setting = 255;
    pev->controller[iController] = setting;
    return ((xreal)ctl->end - ctl->start) * setting * (1.0 / 255.0) + ctl->start;
}

/* 131B20: Server_GetBlendingInterface */
int Server_GetBlendingInterface(int version, void **ppinterface, engine_studio_api_t *pstudio, matrix3x4_t *rotationmatrix, matrix3x4_t *bonetransform)
{
    if (version != 1) return 0;
    *ppinterface = svBlending;
    IEngineStudio = *pstudio;
    g_pRotationMatrix = rotationmatrix;
    g_pBoneTransform = bonetransform;
#ifdef PLATFORM_VITA
    {   /* the server thread's copies of the pointers: its own bone arrays (r_studio_w16.c) */
        extern matrix3x4_t svt_sv_rotationmatrix, svt_sv_bonetransform[];
        svt_sv_g_pRotationMatrix = &svt_sv_rotationmatrix;
        svt_sv_g_pBoneTransform = svt_sv_bonetransform;
    }
#endif
    return 1;
}

/* 131B80: AngleQuaternion */
void AngleQuaternion(const float *angles, float *quaternion)
{
    xreal angle = angles[ROLL] * 0.5, sy = sin(angle), cy = cos(angle);
    angle = angles[YAW] * 0.5;
    xreal sp = sin(angle), cp = cos(angle);
    angle = angles[PITCH] * 0.5;
    float sr = sin(angle), cr = cos(angle);

    float srcp = sr * cp, crsp = cr * sp;
    quaternion[0] = srcp * cy - crsp * sy;
    quaternion[1] = crsp * cy + srcp * sy;
    float crcp = cr * cp;
    quaternion[2] = crcp * sy - sp * sr * cy;
    quaternion[3] = sp * sr * sy + crcp * cy;
}

/* 131C30: QuaternionSlerp (q may be negated) */
void QuaternionSlerp(const float *p, float *q, float t, float *qt)
{
    xreal a = 0, b = 0;
    for (int i = 0; i < 4; i++) {
        a += ((xreal)p[i] - q[i]) * ((xreal)p[i] - q[i]);
        b += ((xreal)p[i] + q[i]) * ((xreal)p[i] + q[i]);
    }
    if (a > b) for (int i = 0; i < 4; i++) q[i] = -q[i];

    xreal cosom = (xreal)q[2] * p[2] + (xreal)q[1] * p[1] + (xreal)p[3] * q[3] + (xreal)p[0] * q[0];
    slerp_cosom = cosom;
    if (1.0 + cosom > 0.000001) {
        if (1.0 - cosom > 0.000001) {
            xreal omega = acos(slerp_cosom);
            slerp_omega = omega;
            slerp_sinom = sin(omega);
            slerp_sclp = sin((1.0 - t) * slerp_omega) / slerp_sinom;
            slerp_sclq = sin((xreal)slerp_omega * t) / slerp_sinom;
        } else {
            slerp_sclq = t;
            slerp_sclp = 1.0 - t;
        }
        for (int i = 0; i < 4; i++) qt[i] = (xreal)slerp_sclp * p[i] + (xreal)slerp_sclq * q[i];
    } else {
        qt[0] = -q[1];
        qt[1] = q[0];
        qt[2] = -q[3];
        qt[3] = q[2];
        slerp_sclp = sin((1.0 - t) * (0.5 * M_PI));
        slerp_sclq = sin(t * (0.5 * M_PI));
        for (int i = 0; i < 3; i++) qt[i] = (xreal)slerp_sclp * p[i] + (xreal)slerp_sclq * qt[i];
    }
}

/* 131E60: QuaternionMatrixZXY (QuaternionMatrix with cyclically shifted axes; only the client's player renderer uses it) */
void QuaternionMatrixZXY(const float *quaternion, matrix3x4_t matrix)
{
    xreal x = quaternion[2], y = quaternion[0], z = quaternion[1], w = quaternion[3];
    matrix[0][0] = 1.0 - 2.0 * y * y - 2.0 * z * z;
    matrix[1][0] = 2.0 * x * y + 2.0 * w * z;
    matrix[2][0] = 2.0 * x * z - 2.0 * w * y;
    matrix[0][1] = 2.0 * x * y - 2.0 * w * z;
    matrix[1][1] = 1.0 - 2.0 * x * x - 2.0 * z * z;
    matrix[2][1] = 2.0 * y * z + 2.0 * w * x;
    matrix[0][2] = 2.0 * x * z + 2.0 * w * y;
    matrix[1][2] = 2.0 * y * z - 2.0 * w * x;
    matrix[2][2] = 1.0 - 2.0 * x * x - 2.0 * y * y;
}

/* 131F40: StudioGetAnim (the animation data of a sequence, loaded on demand for the sequence groups) */
mstudioanim_t *StudioGetAnim(model_t *subModel, mstudioseqdesc_t *seqdesc)
{
    mstudioseqgroup_t *seqgroup = (mstudioseqgroup_t *)((byte *)g_pstudiohdr + g_pstudiohdr->seqgroupindex) + seqdesc->seqgroup;
    if (seqdesc->seqgroup == 0) return (mstudioanim_t *)((byte *)g_pstudiohdr + seqgroup->data + seqdesc->animindex);

    cache_user_t *sequences = subModel->submodels;
    if (!sequences) subModel->submodels = sequences = IEngineStudio.Mem_Calloc(16, sizeof(cache_user_t));
    if (!IEngineStudio.Cache_Check(&sequences[seqdesc->seqgroup])) IEngineStudio.LoadCacheFile(seqgroup->name, &sequences[seqdesc->seqgroup]);
    return (mstudioanim_t *)((byte *)sequences[seqdesc->seqgroup].data + seqdesc->animindex);
}

/* the animation of one blend of a sequence */
static mstudioanim_t *LookupAnimation(model_t *model, mstudioseqdesc_t *seqdesc, int index)
{
    mstudioanim_t *anim = StudioGetAnim(model, seqdesc);
    if (index >= 0 && index <= seqdesc->numblends - 1) anim += index * g_pstudiohdr->numbones;
    return anim;
}

/* 131FD0: StudioCalcBoneAdj */
void StudioCalcBoneAdj(float dadt, float *adj, const byte *pcontroller1, const byte *pcontroller2, int mouthopen)
{
    mstudiobonecontroller_t *ctl = (mstudiobonecontroller_t *)((byte *)g_pstudiohdr + g_pstudiohdr->bonecontrollerindex);
    for (int j = 0; j < g_pstudiohdr->numbonecontrollers; j++, ctl++) {
        int i = ctl->index;
        xreal value;
        if (i <= 3 && ctl->type & STUDIO_RLOOP) {               /* 360 degree wrapping */
            int difference = pcontroller1[i] - pcontroller2[i];
            if (difference > 128 || difference < -128) {
                int a = (pcontroller1[j] + 128) % 256, b = (pcontroller2[j] + 128) % 256;
                value = (b * ((xreal)1 - dadt) + (xreal)a * dadt - 128) * (360.0 / 256.0) + ctl->start;
            } else
                value = (((xreal)1.0 - dadt) * pcontroller2[i] + (xreal)pcontroller1[i] * dadt) * (360.0 / 256.0) + ctl->start;
        } else {
            if (i <= 3) {
                value = (((xreal)1.0 - dadt) * pcontroller2[i] + (xreal)pcontroller1[i] * dadt) * (1.0 / 255.0);
                if (value < 0) value = 0;
            } else
                value = (mouthopen & 0xFF) / 64.0;
            if (value > 1) value = 1;
            value = (1.0 - value) * ctl->start + value * ctl->end;
        }
        switch (ctl->type & STUDIO_TYPES) {
        case STUDIO_XR: case STUDIO_YR: case STUDIO_ZR: adj[j] = value * (M_PI / 180.0); break;
        case STUDIO_X: case STUDIO_Y: case STUDIO_Z: adj[j] = value; break;
        }
    }
}

/* 1321E0: StudioCalcBoneQuaterion */
void StudioCalcBoneQuaterion(int frame, float s, mstudiobone_t *bone, mstudioanim_t *anim, float *adj, float *q)
{
    vec3_t angle1, angle2;
    for (int j = 0; j < 3; j++) {
        if (anim->offset[j + 3] == 0)
            angle2[j] = angle1[j] = bone->value[j + 3];
        else {
            mstudioanimvalue_t *value = (mstudioanimvalue_t *)((byte *)anim + anim->offset[j + 3]);
            int k = frame;
            if (value->num.total < value->num.valid) k = 0;
            while (value->num.total <= k) {                     /* the span with the frame */
                k -= value->num.total;
                value += value->num.valid + 1;
                if (value->num.total < value->num.valid) k = 0;
            }
            if (value->num.valid > k) {
                angle1[j] = value[k + 1].value;
                if (value->num.valid > k + 1) angle2[j] = value[k + 2].value;
                else if (value->num.total > k + 1) angle2[j] = angle1[j];
                else angle2[j] = value[value->num.valid + 2].value;
            } else {
                angle1[j] = value[value->num.valid].value;
                if (value->num.total > k + 1) angle2[j] = angle1[j];
                else angle2[j] = value[value->num.valid + 2].value;
            }
            angle1[j] = (xreal)bone->scale[j + 3] * angle1[j] + bone->value[j + 3];
            angle2[j] = (xreal)bone->scale[j + 3] * angle2[j] + bone->value[j + 3];
        }
        if (bone->bonecontroller[j + 3] != -1) {
            angle1[j] += adj[bone->bonecontroller[j + 3]];
            angle2[j] += adj[bone->bonecontroller[j + 3]];
        }
    }

    if (angle1[0] != angle2[0] || angle1[1] != angle2[1] || angle1[2] != angle2[2]) {
        vec4_t q1, q2;
        AngleQuaternion(angle1, q1);
        AngleQuaternion(angle2, q2);
        QuaternionSlerp(q1, q2, s, q);
    } else
        AngleQuaternion(angle1, q);
}

/* 132380: StudioSlerpBones */
void StudioSlerpBones(vec4_t *q1, vec3_t *pos1, vec4_t *q2, vec3_t *pos2, float s)
{
    if (s < 0) s = 0;
    else if (s > 1.0) s = 1;
    float s1 = FloatStore(1.0 - (xreal)s);
    for (int i = 0; i < g_pstudiohdr->numbones; i++) {
        vec4_t q3;
        QuaternionSlerp(q1[i], q2[i], s, q3);
        for (int k = 0; k < 4; k++) q1[i][k] = q3[k];
        for (int k = 0; k < 3; k++) pos1[i][k] = (xreal)pos1[i][k] * s1 + (xreal)pos2[i][k] * s;
    }
}

/* 1324B0: StudioCalcRotations */
void StudioCalcRotations(mstudiobone_t *bones, int *chain, int chainlength, float *adj, vec3_t *pos, vec4_t *q, mstudioanim_t *anim, float f, float s)
{
    for (int i = chainlength - 1; i >= 0; i--) {
        int j = chain[i];
        StudioCalcBoneQuaterion((int)f, s, &bones[j], &anim[j], adj, q[j]);
        StudioCalcBonePosition((int)f, s, &bones[j], &anim[j], adj, pos[j]);
    }
}

/* 132540: ConcatTransforms */
void ConcatTransforms(matrix3x4_t in1, matrix3x4_t in2, matrix3x4_t out)
{
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 4; j++) {
            xreal sum = (xreal)in1[i][0] * in2[0][j] + (xreal)in1[i][1] * in2[1][j] + (xreal)in1[i][2] * in2[2][j];
            if (j == 3) sum += in1[i][3];
            out[i][j] = sum;
        }
}

/* the player object of an edict of the engine's bone set-up, NULL without one */
static CBasePlayer *PlayerOf(edict_t *ed) { return ed ? (CBasePlayer *)Instance(ENT(&ed->v)) : NULL; }

/* 132680: SV_StudioSetupBones (the engine's blending interface; hit boxes of players use nine way blending) */
void SV_StudioSetupBones(model_t *model, float frame, int sequence, const float *angles, const float *origin, const byte *pcontroller, const byte *pblending, int iBone, edict_t *ed)
{
    int chain[MAXSTUDIOBONES], chainlength = 0;
    float adj[MAXSTUDIOCONTROLLERS];
    matrix3x4_t bonematrix;

    studiohdr_t *hdr = g_pstudiohdr = IEngineStudio.Mod_Extradata(model);
    if (sequence < 0 || sequence >= hdr->numseq) sequence = 0;
    mstudiobone_t *bones = (mstudiobone_t *)((byte *)hdr + hdr->boneindex);
    mstudioseqdesc_t *seqdesc = Sequence(hdr, sequence);
    mstudioanim_t *anim = StudioGetAnim(model, seqdesc);

    if (iBone < -1 || iBone >= hdr->numbones) iBone = 0;
    if (iBone == -1) {
        chainlength = hdr->numbones;
        for (int i = 0; i < chainlength; i++) chain[chainlength - i - 1] = i;
    } else
        for (int i = iBone; i != -1; i = bones[i].parent) chain[chainlength++] = i;     /* only the parent bones */

    float f = 0;
    if (seqdesc->numframes > 1) f = FloatStore((xreal)(seqdesc->numframes - 1) * frame / 256.0);
    float subframe = (int)f, s = FloatStore((xreal)f - subframe);

    StudioCalcBoneAdj(0, adj, pcontroller, pcontroller, 0);
    StudioCalcRotations(bones, chain, chainlength, adj, bonepos, boneq, anim, subframe, s);

    if (seqdesc->numblends == NUM_BLENDING) {
        /* yaw and pitch run over 0-127 (left to middle) and 128-255 (middle to right) */
        CBasePlayer *player = PlayerOf(ed);
        float yaw = player ? player->m_flYaw : 0;
        player = PlayerOf(ed);
        float pitch = player ? player->m_flPitch : 0;
        int first;
        if (yaw <= 127.0) { yaw = FloatStore((xreal)yaw * 2); first = 0; }
        else { yaw = FloatStore(((xreal)yaw - 127.0) * 2); first = 1; }
        if (pitch <= 127.0) pitch = FloatStore((xreal)pitch * 2);
        else { pitch = FloatStore(((xreal)pitch - 127.0) * 2); first += 3; }

        anim = first ? LookupAnimation(model, seqdesc, first) : anim;
        StudioCalcRotations(bones, chain, chainlength, adj, bonepos, boneq, anim, subframe, s);
        anim = LookupAnimation(model, seqdesc, first + 1);
        StudioCalcRotations(bones, chain, chainlength, adj, bonepos2, boneq2, anim, subframe, s);
        anim = LookupAnimation(model, seqdesc, first + 3);
        StudioCalcRotations(bones, chain, chainlength, adj, bonepos3, boneq3, anim, subframe, s);
        anim = LookupAnimation(model, seqdesc, first + 4);
        StudioCalcRotations(bones, chain, chainlength, adj, bonepos4, boneq4, anim, subframe, s);

        yaw = FloatStore((xreal)yaw * (1.0 / 255.0));
        pitch = FloatStore((xreal)pitch * (1.0 / 255.0));
        StudioSlerpBones(boneq, bonepos, boneq2, bonepos2, yaw);
        StudioSlerpBones(boneq3, bonepos3, boneq4, bonepos4, yaw);
        StudioSlerpBones(boneq, bonepos, boneq3, bonepos3, pitch);
    } else if (seqdesc->numblends > 1) {
        anim = StudioGetAnim(model, seqdesc) + g_pstudiohdr->numbones;
        StudioCalcRotations(bones, chain, chainlength, adj, bonepos2, boneq2, anim, subframe, s);
        StudioSlerpBones(boneq, bonepos, boneq2, bonepos2, pblending[0] * (1.0 / 255.0));
    }

    /* the legs of a living player come from the gait sequence */
    if (seqdesc->numblends == NUM_BLENDING && sequence < ANIM_FIRST_DEATH_SEQUENCE && sequence != ANIM_SWIM_1 && sequence != ANIM_SWIM_2) {
        CBasePlayer *player = PlayerOf(ed);
        int copy = TRUE, gaitsequence = player ? player->m_iGaitsequence : 1;
        if (gaitsequence < 0 || gaitsequence >= g_pstudiohdr->numseq) gaitsequence = 0;
        seqdesc = Sequence(g_pstudiohdr, gaitsequence);
        anim = StudioGetAnim(model, seqdesc);
        StudioCalcRotations(bones, chain, chainlength, adj, bonepos2, boneq2, anim, 0, 0);

        for (int i = 0; i < g_pstudiohdr->numbones; i++) {
            if (FStrEq(bones[i].name, "Bip01 Spine")) copy = FALSE;
            else if (FStrEq(bones[bones[i].parent].name, "Bip01 Pelvis")) copy = TRUE;
            if (copy) {
                VectorCopy(bonepos2[i], bonepos[i]);
                for (int k = 0; k < 4; k++) boneq[i][k] = boneq2[i][k];
            }
        }
    }

    AngleMatrix(angles, *g_pRotationMatrix);
    for (int i = 0; i < 3; i++) (*g_pRotationMatrix)[i][3] = origin[i];
    for (int i = chainlength - 1; i >= 0; i--) {
        int j = chain[i];
        QuaternionMatrix(boneq[j], bonematrix);
        for (int k = 0; k < 3; k++) bonematrix[k][3] = bonepos[j][k];
        ConcatTransforms(bones[j].parent == -1 ? *g_pRotationMatrix : g_pBoneTransform[bones[j].parent], bonematrix, g_pBoneTransform[j]);
    }
}
