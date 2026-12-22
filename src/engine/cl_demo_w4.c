/* cl_demo_w4.c - demo recording and playback (GoldSrc cl_demo.c; decompiled from default.xbe) */
#include "engine_w4.h"
#include "filesystem_w4.h"

GLOBAL(int, cls_netchan_sequences[7]);    /* 781320: cls.netchan incoming_sequence, incoming_acknowledged,
                                             incoming_reliable_acknowledged, incoming_reliable_sequence,
                                             outgoing_sequence, reliable_sequence, last_reliable_sequence */
GLOBAL(FileHandle_t, cls_demofile);       /* 78546C */
GLOBAL(float, cls_demostarttime);         /* 785460 */
GLOBAL(int, cls_demostartframe);          /* 785464 */
GLOBAL(double, realtime);                 /* 6CE040 */
GLOBAL(int, host_framecount);             /* 6CE048 */

enum { dem_norewind = 1, dem_read = 2, dem_cmd = 3, dem_clientdata = 4, dem_nextsection = 5, dem_event = 6,
       dem_weaponanim = 7, dem_sound = 8, dem_demobuffer = 9 };

/* 020090: CL_WriteDemoSequence (esi = file) */
void CL_WriteDemoSequence(FileHandle_t file)
{
    for (int i = 0; i < 7; i++) FS_Write(&cls_netchan_sequences[i], 4, file);
}

/* 020120: CL_ReadDemoSequence */
void CL_ReadDemoSequence(void)
{
    for (int i = 0; i < 7; i++) FS_Read(&cls_netchan_sequences[i], 4, cls_demofile);
}

/* the command byte, the time since the demo started and the frame count (inlined by the original) */
static void CL_WriteDemoCmdHeader(unsigned char cmd)
{
    FS_Write(&cmd, 1, cls_demofile);
    float f = realtime - cls_demostarttime;
    FS_Write(&f, 4, cls_demofile);
    int frame = host_framecount - cls_demostartframe;
    FS_Write(&frame, 4, cls_demofile);
}

/* 020490: CL_WriteDemoClientData - 32 bytes the client.dll hands over (origin, viewangles, weapon bits, fov) */
void CL_WriteDemoClientData(const void *data)
{
    if (!cls_demofile) return;
    CL_WriteDemoCmdHeader(dem_clientdata);
    FS_Write(data, 32, cls_demofile);
}

/* 020530: CL_WriteDemoWeaponAnim */
void CL_WriteDemoWeaponAnim(int anim, int body)
{
    if (!cls_demofile) return;
    CL_WriteDemoCmdHeader(dem_weaponanim);
    FS_Write(&anim, 4, cls_demofile);
    FS_Write(&body, 4, cls_demofile);
}
