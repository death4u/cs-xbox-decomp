/* glue.c: image globals and stubs for the flat test image */
void Sys_Error(const char *fmt, ...) { for (;;) __asm__ volatile("hlt"); }
