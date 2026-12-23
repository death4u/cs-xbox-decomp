/* delta_w40.c - delta.c: field lookup, TestDelta, description parsing (delta.lst), registry and stats (agent w40) */
#include "delta_w40.h"

/* strlen as the compiler inlines it (the callers only test it for > 0) */
static inline int w40_strlen(const char *s)
{
    int n = 0;
    while (s[n])
        n++;
    return n;
}
/* Q_strncpy(dest, src, 31) as the compiler inlines it */
static inline void w40_strncpy31(char *d, const char *s)
{
    int n = 31;
    while (n-- != 0) {
        *d++ = *s;
        if (!*++s)
            break;
    }
    if (n > 0)
        *d = 0;
}

/* 043E50: DELTA_FindFieldIndex - the field's index by name (any case), -1 with a warning */
int DELTA_FindFieldIndex(w40_delta_t *pFields, const char *fieldname)
{
    int i;

    for (i = 0; i < pFields->fieldCount; i++)
        if (!Q_stricmp_w38(pFields->pdd[i].fieldName, fieldname))
            return i;
    Con_Printf("DELTA_FindFieldIndex:  Warning, couldn't find %s\n", fieldname);
    return -1;
}

/* 043F80: DELTA_TestDelta - the number of bits a delta from -> to would need (strings get marked) */
int DELTA_TestDelta(const byte *from, const byte *to, w40_delta_t *pFields)
{
    int i, fieldType, different, length;
    int fieldCount = pFields->fieldCount;
    int neededBits = 0, highestBit = -1;
    w40_delta_desc_t *pTest;
    const char *st1, *st2;

    for (i = 0, pTest = pFields->pdd; i < fieldCount; i++, pTest++) {
        fieldType = pTest->fieldType & ~W40_DT_SIGNED;
        switch (fieldType) {
        case W40_DT_FLOAT:
        case W40_DT_INTEGER:
        case W40_DT_ANGLE:
            different = *(const int *)W40_FIELD(from, pTest) != *(const int *)W40_FIELD(to, pTest);
            break;
        case W40_DT_BYTE:
            different = *(const char *)W40_FIELD(from, pTest) != *(const char *)W40_FIELD(to, pTest);
            break;
        case W40_DT_SHORT:
            different = *(const short *)W40_FIELD(from, pTest) != *(const short *)W40_FIELD(to, pTest);
            break;
        case W40_DT_TIMEWINDOW_8:
            different = Q_ftol(*(const float *)W40_FIELD(from, pTest) * 100.0) != Q_ftol(*(const float *)W40_FIELD(to, pTest) * 100.0);
            break;
        case W40_DT_TIMEWINDOW_BIG:
            different = Q_ftol(*(const float *)W40_FIELD(from, pTest) * 1000.0) != Q_ftol(*(const float *)W40_FIELD(to, pTest) * 1000.0);
            break;
        case W40_DT_STRING:
            st1 = (const char *)W40_FIELD(from, pTest);
            st2 = (const char *)W40_FIELD(to, pTest);
            different = 0;
            length = 0;
            while (*st2) {
                if (!different && tolower(*st2) != tolower(*st1)) {
                    pTest->flags |= 1;   /* FDT_MARK */
                    different = 1;
                }
                length++;
                st1++;
                st2++;
            }
            if (different)
                neededBits += length * 8 + 8;
            continue;
        default:
            Con_Printf("Bad field type %i\n", fieldType);
            continue;
        }
        if (different) {
            neededBits += pTest->significant_bits;
            highestBit = i;
        }
    }
    if (highestBit != -1)
        neededBits += (highestBit & ~7) + 8;
    return neededBits;
}

/* 044FA0: DELTA_LookupEncoder (ecx = name) */
w40_encoder_t DELTA_LookupEncoder(const char *name)
{
    w38_delta_encoder_t *p;

    for (p = g_encoders; p; p = p->next)
        if (!Q_stricmp_w38(name, p->name))
            return (w40_encoder_t)p->conditionalencode;
    return NULL;
}

/* 045020: DELTA_BuildFromLinks - the parsed fields (a list built backwards) as a dynamic delta_t; frees the links
 * (DELTA_ReverseLinks, DELTA_CountLinks inlined) */
w40_delta_t *DELTA_BuildFromLinks(w40_delta_link_t **pplinks)
{
    w40_delta_t *pdesc;
    w40_delta_desc_t *pdesc_dd, *pcur;
    w40_delta_link_t *p, *n, *prev;
    int count, i;

    pdesc = (w40_delta_t *)malloc(sizeof(*pdesc));
    for (i = 0; i < (int)(sizeof(*pdesc) / 4); i++)
        ((int *)pdesc)[i] = 0;

    /* DELTA_ReverseLinks */
    prev = NULL;
    n = NULL;
    for (p = *pplinks; p; p = n) {
        n = p->next;
        p->next = prev;
        prev = p;
    }
    *pplinks = prev;

    /* DELTA_CountLinks */
    count = 0;
    for (p = *pplinks; p; p = p->next)
        count++;

    pdesc_dd = (w40_delta_desc_t *)malloc(count * sizeof(w40_delta_desc_t));
    for (i = 0; i < count * (int)sizeof(w40_delta_desc_t); i++)
        ((byte *)pdesc_dd)[i] = 0;

    for (p = *pplinks, pcur = pdesc_dd; p; p = p->next, pcur++) {
        *pcur = *p->delta;
        free(p->delta);
        p->delta = NULL;
    }
    /* DELTA_FreeLinks */
    for (p = *pplinks; p; p = n) {
        n = p->next;
        free(p);
    }
    *pplinks = NULL;

    pdesc->dynamic = 1;
    pdesc->fieldCount = count;
    pdesc->pdd = pdesc_dd;
    return pdesc;
}

/* 045140: DELTA_FindOffset - the field's offset in the definition table (Sys_Error if missing) */
int DELTA_FindOffset(int count, w40_delta_definition_t *pdef, const char *fieldname)
{
    int i;

    for (i = 0; i < count; i++)
        if (!Q_stricmp_w38(fieldname, pdef[i].fieldName))
            return pdef[i].fieldOffset;
    Sys_Error("Couldn't find offset for %s!!!\n", fieldname);
    return 0;
}

/* 0451E0: DELTA_ParseType (ebx = pdelta) - "DT_X | DT_Y ," */
int DELTA_ParseType(w40_delta_desc_t *pdelta, char **pstream)
{
    for (;;) {
        *pstream = eng_COM_Parse(*pstream);
        if (w40_strlen(eng_com_token) <= 0) {
            Con_Printf("DELTA_ParseField:  Expecting fieldtype info\n");
            return 0;
        }
        if (!Q_stricmp_w38(eng_com_token, "|"))
            continue;
        if (!Q_stricmp_w38(eng_com_token, ","))
            return 1;
        if (!Q_stricmp_w38(eng_com_token, "DT_SIGNED"))
            pdelta->fieldType |= W40_DT_SIGNED;
        else if (!Q_strncasecmp("DT_BYTE", eng_com_token, 99999))
            pdelta->fieldType |= W40_DT_BYTE;
        else if (!Q_strncasecmp("DT_SHORT", eng_com_token, 99999))
            pdelta->fieldType |= W40_DT_SHORT;
        else if (!Q_strncasecmp("DT_FLOAT", eng_com_token, 99999))
            pdelta->fieldType |= W40_DT_FLOAT;
        else if (!Q_strncasecmp("DT_INTEGER", eng_com_token, 99999))
            pdelta->fieldType |= W40_DT_INTEGER;
        else if (!Q_strncasecmp("DT_ANGLE", eng_com_token, 99999))
            pdelta->fieldType |= W40_DT_ANGLE;
        else if (!Q_strncasecmp("DT_TIMEWINDOW_8", eng_com_token, 99999))
            pdelta->fieldType |= W40_DT_TIMEWINDOW_8;
        else if (!Q_strncasecmp("DT_TIMEWINDOW_BIG", eng_com_token, 99999))
            pdelta->fieldType |= W40_DT_TIMEWINDOW_BIG;
        else if (!Q_strncasecmp("DT_STRING", eng_com_token, 99999))
            pdelta->fieldType |= W40_DT_STRING;
        else {
            Sys_Error("DELTA_ParseField:  Unknown type or type flag %s\n", eng_com_token);
            return 0;
        }
    }
}

/* 045440: DELTA_ParseField (eax = pField, esi = pstream) -
 * DEFINE_DELTA( name, type, bits, premultiply ) or DEFINE_DELTA_POST( name, type, bits, premultiply, postmultiply ) */
int DELTA_ParseField(int count, w40_delta_definition_t *pdefinition, w40_delta_link_t *pField, char **pstream)
{
    int readpost = 0;

    if (Q_strncasecmp("DEFINE_DELTA", eng_com_token, 99999)) {
        if (Q_strncasecmp("DEFINE_DELTA_POST", eng_com_token, 99999)) {
            Sys_Error("DELTA_ParseField:  Expecting DEFINE_*, got %s\n", eng_com_token);
            return 0;
        }
        readpost = 1;
    }
    *pstream = eng_COM_Parse(*pstream);
    if (Q_strncasecmp("(", eng_com_token, 99999)) {
        Sys_Error("DELTA_ParseField:  Expecting (, got %s\n", eng_com_token);
        return 0;
    }
    *pstream = eng_COM_Parse(*pstream);
    if (w40_strlen(eng_com_token) <= 0) {
        Sys_Error("DELTA_ParseField:  Expecting fieldname\n");
        return 0;
    }
    w40_strncpy31(pField->delta->fieldName, eng_com_token);
    pField->delta->fieldName[31] = 0;
    pField->delta->fieldOffset = DELTA_FindOffset(count, pdefinition, eng_com_token);

    *pstream = eng_COM_Parse(*pstream);
    if (!DELTA_ParseType(pField->delta, pstream))
        return 0;

    *pstream = eng_COM_Parse(*pstream);
    pField->delta->fieldSize = 1;
    pField->delta->significant_bits = Q_atoi(eng_com_token);
    *pstream = eng_COM_Parse(*pstream);
    *pstream = eng_COM_Parse(*pstream);
    pField->delta->premultiply = (float)Q_atof(eng_com_token);
    if (readpost) {
        *pstream = eng_COM_Parse(*pstream);
        *pstream = eng_COM_Parse(*pstream);
        pField->delta->postmultiply = (float)atof(eng_com_token);
    } else {
        pField->delta->postmultiply = 1.0f;
    }

    *pstream = eng_COM_Parse(*pstream);
    if (Q_strncasecmp(")", eng_com_token, 99999)) {
        Con_Printf("DELTA_ParseField:  Expecting ), got %s\n", eng_com_token);
        return 0;
    }
    *pstream = eng_COM_Parse(*pstream);
    if (Q_strncasecmp(",", eng_com_token, 99999))
        s_com_token_unget = 1;   /* COM_UngetToken */
    return 1;
}

/* 045670: DELTA_FreeDescription (esi = ppdesc) */
void DELTA_FreeDescription(w40_delta_t **ppdesc)
{
    if (ppdesc && *ppdesc) {
        if ((*ppdesc)->dynamic)
            free((*ppdesc)->pdd);
        free(*ppdesc);
        *ppdesc = NULL;
    }
}

/* 0457B0: DELTA_FindDefinition (ecx = name) - a definition table registered with DELTA_AddDefinition */
w40_delta_definition_t *DELTA_FindDefinition(const char *name, int *count)
{
    delta_definition_list_t *p;

    *count = 0;
    for (p = g_defs; p; p = p->next) {
        if (!Q_stricmp_w38(name, p->ptypename)) {
            *count = p->numelements;
            return (w40_delta_definition_t *)p->pdefinition;
        }
    }
    return NULL;
}

/* 045840: DELTA_SkipDescription (edi = pstream) - up to the closing } */
void DELTA_SkipDescription(char **pstream)
{
    *pstream = eng_COM_Parse(*pstream);
    do {
        *pstream = eng_COM_Parse(*pstream);
        if (w40_strlen(eng_com_token) <= 0) {
            Sys_Error("Error during description skip");
            return;
        }
    } while (Q_stricmp_w38(eng_com_token, "}"));
}

/* 0458D0: DELTA_ParseOneField (eax = ppstream) - the fields of one { } block */
int DELTA_ParseOneField(char **ppstream, w40_delta_link_t **pplist, int count, w40_delta_definition_t *pdefinition)
{
    w40_delta_link_t *newlink, link;
    int i;

    for (;;) {
        if (!Q_stricmp_w38(eng_com_token, "}")) {
            s_com_token_unget = 1;   /* COM_UngetToken */
            return 1;
        }
        *ppstream = eng_COM_Parse(*ppstream);
        if (w40_strlen(eng_com_token) <= 0)
            return 1;
        link.next = NULL;
        link.delta = NULL;
        link.delta = (w40_delta_desc_t *)malloc(sizeof(w40_delta_desc_t));
        for (i = 0; i < (int)(sizeof(w40_delta_desc_t) / 4); i++)
            ((int *)link.delta)[i] = 0;
        if (!DELTA_ParseField(count, pdefinition, &link, ppstream))
            return 0;
        newlink = (w40_delta_link_t *)malloc(sizeof(w40_delta_link_t));
        newlink->next = NULL;
        newlink->delta = NULL;
        newlink->delta = link.delta;
        newlink->next = *pplist;
        *pplist = newlink;
    }
}

/* 0459F0: DELTA_ParseDescription - "name datatype [none | source encoder] { fields }" blocks of delta.lst */
int DELTA_ParseDescription(const char *name, w40_delta_t **ppdesc, char *pstream)
{
    w40_delta_link_t *links = NULL;
    w40_delta_definition_t *pdefinition;
    char encoder[32];
    char source[32];
    int count = 0;

    encoder[0] = 0;
    if (!ppdesc) {
        Sys_Error("DELTA_ParseDescription with no delta_description_t\n");
        return 0;
    }
    *ppdesc = NULL;
    if (!pstream) {
        Sys_Error("DELTA_ParseDescription with no data stream\n");
        return 0;
    }
    for (;;) {
        pstream = eng_COM_Parse(pstream);
        if (w40_strlen(eng_com_token) <= 0)
            break;
        if (Q_strncasecmp(name, eng_com_token, 99999)) {
            DELTA_SkipDescription(&pstream);
            continue;
        }
        pdefinition = DELTA_FindDefinition(eng_com_token, &count);
        if (!pdefinition) {
            Sys_Error("DELTA_ParseDescription:  Unknown data type:  %s\n", eng_com_token);
            return 0;
        }
        pstream = eng_COM_Parse(pstream);
        if (w40_strlen(eng_com_token) <= 0) {
            Sys_Error("DELTA_ParseDescription:  Unknown encoder :  %s\nValid values:\nnone\ngamedll funcname\nclientdll funcname\n", eng_com_token);
            return 0;
        }
        if (Q_strncasecmp("none", eng_com_token, 99999)) {
            w40_strncpy31(source, eng_com_token);
            pstream = eng_COM_Parse(pstream);
            if (w40_strlen(eng_com_token) <= 0) {
                Sys_Error("DELTA_ParseDescription:  Expecting encoder\n");
                return 0;
            }
            w40_strncpy31(encoder, eng_com_token);
            encoder[31] = 0;
        }
        for (;;) {
            pstream = eng_COM_Parse(pstream);
            if (w40_strlen(eng_com_token) <= 0)
                break;
            if (!Q_stricmp_w38(eng_com_token, "}"))
                break;
            if (Q_stricmp_w38(eng_com_token, "{")) {
                Con_Printf("DELTA_ParseDescription:  Expecting {, got %s\n", eng_com_token);
                return 0;
            }
            if (!DELTA_ParseOneField(&pstream, &links, count, pdefinition))
                return 0;
        }
    }
    *ppdesc = DELTA_BuildFromLinks(&links);
    if (w40_strlen(encoder) > 0) {
        w40_strncpy31((*ppdesc)->conditionalencodename, encoder);
        (*ppdesc)->conditionalencodename[31] = 0;
        (*ppdesc)->conditionalencode = NULL;
    }
    return 1;
}

/* 045DA0: DELTA_Load - parses the description `name` of a file (COM_LoadFile(pszFile, 5, NULL) inlined) */
int DELTA_Load(const char *name, w40_delta_t **ppdesc, const char *pszFile)
{
    char *pbuf;
    int bret;

    pbuf = (char *)COM_LoadFile_w40(pszFile, 5, NULL);
    if (!pbuf) {
        Sys_Error("DELTA_Load:  Couldn't load file %s\n", pszFile);
        return 0;
    }
    bret = DELTA_ParseDescription(name, ppdesc, pbuf);
    free(pbuf);
    return bret;
}

/* 045F70: DELTA_RegisterDescription (eax = name) - the Xbox build only registers the name (no description loaded) */
void DELTA_RegisterDescription(const char *name)
{
    w38_delta_registry_t *p;
    char *s = NULL;
    int len;

    p = (w38_delta_registry_t *)malloc(sizeof(*p));
    p->next = NULL;
    p->name = NULL;
    p->pdesc = NULL;
    p->next = g_deltaregistry;
    g_deltaregistry = p;
    if (name) {   /* X_StrDup inlined: NULL for "" or out of memory */
        len = w40_strlen(name);
        if (len) {
            s = (char *)malloc(len + 1);
            if (s) {
                int i;
                for (i = 0; i < len + 1; i++)
                    s[i] = name[i];
            }
        }
    }
    p->pdesc = NULL;
    p->name = s;
}

/* 0460F0: DELTA_ClearStats_f - "delta_clear" */
void DELTA_ClearStats_f(void)
{
    w38_delta_registry_t *p;
    w40_delta_t *d;
    int i;

    Con_Printf("Clearing delta stats\n");
    for (p = g_deltaregistry; p; p = p->next) {
        d = (w40_delta_t *)p->pdesc;
        if (!d)
            continue;
        for (i = 0; i < d->fieldCount; i++) {
            d->pdd[i].sendcount = 0;
            d->pdd[i].receivedcount = 0;
        }
    }
}

/* 046150: DELTA_PrintStats (eax = name, edi = p) */
void DELTA_PrintStats(const char *name, w40_delta_t *p)
{
    int i;
    w40_delta_desc_t *dt;

    if (!p)
        return;
    Con_Printf("Stats for '%s'\n", name);
    for (i = 0; i < p->fieldCount; i++) {
        dt = &p->pdd[i];
        Con_Printf("  %02i % 10s:  s % 5i r % 5i\n", i + 1, dt->fieldName, dt->sendcount, dt->receivedcount);
    }
    Con_Printf("\n");
}

/* 0461B0: DELTA_DumpStats_f - "delta_stats" */
void DELTA_DumpStats_f(void)
{
    w38_delta_registry_t *p;

    Con_Printf("Delta Stats\n");
    for (p = g_deltaregistry; p; p = p->next)
        DELTA_PrintStats(p->name, (w40_delta_t *)p->pdesc);
}

/* 03F540: COM_LoadFile - the whole file into memory of the kind usehunk asks for, with a 0 after it */
byte *COM_LoadFile(const char *path, int usehunk, int *pLength)
{
    return COM_LoadFile_w40(path, usehunk, pLength);
}
