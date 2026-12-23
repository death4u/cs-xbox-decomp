#ifndef XMATH_C2_H
#define XMATH_C2_H
/* math functions on the x87 stack: 80 bits in the test image, double elsewhere */
#ifdef XREAL_X87
long double cosl(long double); long double sinl(long double); long double sqrtl(long double); long double atan2l(long double, long double); long double powl(long double, long double);
#define xpow(x, y) powl(x, y)
#define xcos(x) cosl(x)
#define xsin(x) sinl(x)
#define xatan2(y, x) atan2l(y, x)
#ifndef xsqrt
#define xsqrt(x) __builtin_sqrtl(x)
#endif
#else
double atan2(double, double); double pow(double, double);
#define xpow(x, y) pow(x, y)
#define xcos(x) cos(x)
#define xsin(x) sin(x)
#define xatan2(y, x) atan2(y, x)
#ifndef xsqrt
#define xsqrt(x) sqrt(x)
#endif
#endif
#endif
