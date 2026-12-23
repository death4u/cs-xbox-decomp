#ifndef SV_SECURE_C2_H
#define SV_SECURE_C2_H
/* sv_secure_c2.h: the anti-cheat module (VAC) of the dedicated PC server: a part for the server and one for the clients */
typedef struct { byte *data; unsigned int size; byte md5[16]; } secure_module_t;
_Static_assert(sizeof(secure_module_t) == 0x18, "secure_module_t");
GLOBAL(secure_module_t, g_serverModule);         /* 636D60: in use */
GLOBAL(secure_module_t, g_clientModule);         /* 636D78 */
GLOBAL(secure_module_t, g_newServerModule);      /* 636D90: downloaded */
GLOBAL(secure_module_t, g_newClientModule);      /* 636DA8 */
GLOBAL(double, g_secureNextTime);                /* 636DC0: next look for an update */
GLOBAL(int, g_bSecureServer);                    /* 636DC8 */
static inline void SV_FreeSecureModule_inl(secure_module_t *module)
{
    if (module->data) free(module->data);
    memset(module, 0, sizeof(*module));
}
#endif
