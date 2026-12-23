/* st0_w5.c: test wrappers that store a function's x87 return value (st0) as 80 bits at 0x0C00F000 */
#include "mathlib.h"
xreal CL_DemoTime(void);
void w5_st0_CL_DemoTime(void) { *(volatile long double *)0x0C00F000 = CL_DemoTime(); }
