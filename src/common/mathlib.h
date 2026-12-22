#ifndef MATHLIB_H
#define MATHLIB_H
typedef float vec3_t[3];
typedef float vec4_t[4];
vec4_t *__attribute__((stdcall)) Vec3TransformRowMat4(vec4_t *out, const float *v, const float *m);
vec4_t *__attribute__((stdcall)) Vec4TransformRowMat4(vec4_t *out, const float *v, const float *m);
#endif
