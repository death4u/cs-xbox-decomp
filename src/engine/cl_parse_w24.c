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
