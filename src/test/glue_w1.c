/* glue_w1.c: weak stand-ins for utilities of the original that world_w1.c calls (common.c) */
__attribute__((weak)) int Q_strlen(const char *s) { int n = 0; while (s[n]) n++; return n; }
__attribute__((weak)) void Q_memcpy(void *d, const void *s, int n) { for (int i = 0; i < n; i++) ((char *)d)[i] = ((const char *)s)[i]; }
__attribute__((weak)) void Q_memset(void *d, int c, int n) { for (int i = 0; i < n; i++) ((char *)d)[i] = (char)c; }
