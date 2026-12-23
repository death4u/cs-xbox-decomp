/* wad_c2.c - what is left of Quake's wad.c */
/* 0B6860: W_CleanupName - lower case, padded to 16 bytes so that names can be compared as numbers */
void W_CleanupName(const char *in, char *out)
{
    int i, c;
    for (i = 0; i < 16; i++) {
        c = in[i];
        if (!c) break;
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        out[i] = c;
    }
    for (; i < 16; i++) out[i] = 0;
}
