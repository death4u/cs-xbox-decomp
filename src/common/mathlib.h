#ifndef MATHLIB_H
#define MATHLIB_H
/* xreal: intermediates the original keeps on the x87 stack (80-bit).  The test image builds with XREAL_X87 so the
 * comparison with the original is exact; the Vita build uses double. */
#ifdef XREAL_X87
typedef long double xreal;
#else
typedef double xreal;
#endif
/* GLOBAL(type, decl): a global of the original game.  The test image uses the original's storage (addresses in
 * src/test/globals.ld); the Vita build defines it. */
#ifdef DECOMP_TEST
#define GLOBAL(t, d) extern t d
#else
#define GLOBAL(t, d) extern t d   /* original globals live in the original data image (port/gen/symbols.ld) */
#endif
/* 64-bit members of structures laid out like the original where they are only 4-byte aligned: ARM would align them to 8 and
 * move everything behind them (tools/layout_check.py compares all layouts) */
typedef long long __attribute__((aligned(4))) int64_a4;
typedef double __attribute__((aligned(4))) double_a4;
/* 1-aligned views (round 19): Xbox structures are packed (entity_state_t is 0xFB bytes, cl_entity_t's curstate at
 * 0x1FE, sprite frames 2-aligned in their file), and ARMv7's VLDR / VSTR / LDRD / LDM need word alignment on a Vita
 * (Vita3K does not fault).  Data that may be misaligned is read and written through these: the same values. */
typedef float __attribute__((aligned(1))) ufloat;
typedef int __attribute__((aligned(1))) uint32_u;
typedef float vec3_t[3];
typedef float vec4_t[4];
typedef struct mplane_s { float normal[3]; float dist; unsigned char type, signbits, pad[2]; } mplane_t;
vec4_t *__attribute__((stdcall)) Vec3TransformRowMat4(vec4_t *out, const float *v, const float *m);
vec4_t *__attribute__((stdcall)) Vec4TransformRowMat4(vec4_t *out, const float *v, const float *m);
#define PITCH 0
#define YAW 1
#define ROLL 2
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
double sin(double); double cos(double); double sqrt(double);
void AngleVectors(const float *angles, float *forward, float *right, float *up);
void NormalizeAngles(float *angles);
void InterpolateAngles(float *start, float *end, float *output, float frac);
void VectorTransform(const float *in1, const float in2[3][4], float *out);
int VectorCompare(const float *v1, const float *v2);
int BoxOnPlaneSide(const float *emins, const float *emaxs, const mplane_t *p);
#endif
