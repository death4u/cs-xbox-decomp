/* w9: XAPI (stdcall) the SXWad reader calls */
PROVIDE(CreateFileA = 0x1FE8E5);
PROVIDE(ReadFile = 0x1FED71);
PROVIDE(CloseHandle = 0x1FF2F2);
PROVIDE(GetFileSize = 0x1FF2B7);
PROVIDE(CreateEventA = 0x2009BD);
PROVIDE(SetEvent = 0x200A1E);
PROVIDE(ResetEvent = 0x200A3E);
PROVIDE(WaitForSingleObject = 0x200AF2);
PROVIDE(Sleep = 0x200B04);
PROVIDE(GetOverlappedResult = 0x2019E9);
PROVIDE(GetLastError = 0x20197C);
/* w9: zlib 1.1.4 (library) */
PROVIDE(inflate = 0x24099A);
PROVIDE(inflateEnd = 0x240860);
PROVIDE(inflateInit_ = 0x240983);
/* w9: SXWad defaults */
g_sxwad_fatal = 0x552CEC;
g_sxwad_fatal_ctx = 0x552CF0;
g_sxwad_print = 0x552CF4;
g_sxwad_print_ctx = 0x552CF8;
g_sxwad_wait = 0x552CFC;
g_sxwad_wait_ctx = 0x552D00;
g_sxwad_skipbuf = 0x5CFDF8;
