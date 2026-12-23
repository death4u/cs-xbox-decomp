/* startup_p2.c - start-up pieces found unowned by tools/reach.py (agent p2) */
void DirtyDisc_ShowScreen(void);                /* 108470 (cl_dll/xbox_util_c2.c) */

/* 0BF330: FUN_000bf330 (untested: a single jmp to DirtyDisc_ShowScreen 108470; CS_main stores it in g_pfn552CEC, the
 * file system's "the disc cannot be read" callback) */
void FUN_000bf330(void)
{
    DirtyDisc_ShowScreen();
}
