/* r_part_p4.c - r_part.c: the "pointfile" command (agent p4) */
#include "p4_test_redirect.h"   /* first: the test image calls the originals of the functions listed there */
#include "cl_w30.h"
#undef R_ReadPointFile_f
typedef struct _p4_FILE p4_FILE;
p4_FILE *fopen(const char *name, const char *mode);
int fscanf(p4_FILE *f, const char *format, ...);
int fclose(p4_FILE *f);
int _snprintf(char *buf, unsigned n, const char *fmt, ...);
void COM_StripExtension(const char *in, char *out);     /* 03EE10 (esi = in) */
GLOBAL(vec3_t, vec3_origin);                            /* 551DFC */
void Con_Printf(const char *fmt, ...);                  /* 040790 */

/* 083220: R_ReadPointFile_f - "pointfile": maps\<map>.pts (from a leaking compile) as particles that stay */
void R_ReadPointFile_f(void)
{
    p4_FILE *f;
    vec3_t org;
    int c;
    w30_particle_t *p;
    char name[0x104], base[0x100], *s;
    COM_StripExtension((const char *)cl_worldmodel, base);   /* cl.worldmodel->name */
    _snprintf(name, sizeof(name), "%s.pts", base);
    for (s = name; *s; s++)
        if (*s == '/') *s = '\\';
    f = fopen(name, "rb");
    if (!f) {
        Con_Printf("couldn't open %s\n", name);
        return;
    }
    Con_Printf("Reading %s...\n", name);
    c = 0;
    while (fscanf(f, "%f %f %f\n", &org[0], &org[1], &org[2]) == 3) {
        c++;
        if (!free_particles) {
            Con_Printf("Not enough free particles\n");
            break;
        }
        p = free_particles;
        free_particles = p->next;
        p->next = active_particles;
        active_particles = p;
        p->die = 99999;
        p->packedColor = 0;
        p->type = 0;   /* pt_static */
        p->color = (byte)-c & 15;
        p->vel[0] = vec3_origin[0];
        p->vel[1] = vec3_origin[1];
        p->vel[2] = vec3_origin[2];
        p->org[0] = org[0];
        p->org[1] = org[1];
        p->org[2] = org[2];
    }
    fclose(f);
    Con_Printf("%i points read\n", c);
}
