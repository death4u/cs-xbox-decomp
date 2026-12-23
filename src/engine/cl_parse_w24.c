/* cl_parse_w24.c - client message parsing continued (cl_parse.c 0x02CFA0..), agent w24 */
#include "cl_w24.h"

/* 02CFA0: CL_SendConsistencyInfo (ebx = msg) */
void CL_SendConsistencyInfo(sizebuf_t *msg)
{
    int i, start, length;
    consistency_t *pc;
    byte *p;
    char filename[260];
    vec3_t mins, maxs;
    byte md5[16];

    if (!cl_need_force_consistency_response)
        return;
    cl_need_force_consistency_response = 0;
    *(byte *)SZ_GetSpace(msg, 1) = clc_fileconsistency;
    start = msg->cursize;
    p = SZ_GetSpace(msg, 2);
    p[0] = 0;
    p[1] = 0;
    MSG_StartBitWritingInline(msg);
    for (i = 0; i < cl_num_consistency; i++) {
        pc = &cl_consistency_list[i];
        MSG_WriteBits(1, 1);
        MSG_WriteBits(pc->orig_index, 12);
        if (pc->issound)
            Q_snprintf(filename, 260, "sound/%s", pc->filename);
        else {
            Q_strncpyInline(filename, pc->filename, 259);
            filename[259] = 0;
        }
        switch (pc->check_type) {
        case 0:
            MD5_Hash_File(md5, filename, 0, 0);
            pc->value = *(int *)md5;
            MSG_WriteBits(pc->value, 32);
            break;
        case 1:
        case 2:
        case 3:
            if (!R_GetStudioBounds(filename, mins, maxs)) {
                Host_Error("Unable to find %s\n", filename);
                return;
            }
            for (int k = 0; k < 12; k++)
                MSG_WriteBits(((byte *)mins)[k], 8);
            for (int k = 0; k < 12; k++)
                MSG_WriteBits(((byte *)maxs)[k], 8);
            break;
        default:
            Host_Error("Unknown consistency type %i\n", pc->check_type);
            return;
        }
    }
    MSG_WriteBits(0, 1);
    MSG_EndBitWritingInline();
    length = msg->cursize - start - 2;
    *(short *)(msg->data + start) = length;
    COM_Munge2(msg->data + start + 2, length, cl_servercount);
}

/* 02D350: CL_RegisterResources (eax = msg) - all resources are on hand: set up the world model and ask for spawn */
void CL_RegisterResources(sizebuf_t *msg)
{
    int crc;

    if (cls_dl_custom) {
        cls_dl_custom = 0;
        return;
    }
    if (cls_signon == 2 && cls_state == ca_active)
        return;
    if (fs_startup_timings.value != 0.0f)
        Sys_FloatTime();
    if (!cls_demoplayback)
        CL_SendConsistencyInfo(msg);
    cl_worldmodel = cl_model_precache[1];
    *(model_t **)(cl_entities + 0x70C) = cl_model_precache[1];   /* cl_entities[0].model */
    if (!cl_worldmodel)
        Sys_Error("Client world model is NULL\n");
    Unk_0C3B10();
    CL_PrecacheBSPModels((const char *)cl_model_precache[1]);    /* its name */
    if (cls_state == 1)
        return;
    UI_LoadXPR("PieMenuUI");
    Unk_04F8D0();
    cl_551D9C = 0;
    if (!cls_td_unk[0]) {
        crc = cl_77F7C0;   /* cl.mapCRC */
        *(byte *)SZ_GetSpace(msg, 1) = clc_stringcmd;
        COM_Munge((byte *)&crc, 4, (-1 - cl_servercount) & 0xFF);
        MSG_WriteString(msg, va("spawn %i %i", cl_servercount, crc));
    }
    Unk_033A50();
    if (fs_startup_timings.value != 0.0f)
        Sys_FloatTime();
}
