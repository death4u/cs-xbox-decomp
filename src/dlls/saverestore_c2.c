/* saverestore_c2.c - save/restore buffers (decompiled from default.xbe; Half-Life SDK util.cpp, CSaveRestoreBuffer / CSave / CRestore) */
#include "util_c2.h"

GLOBAL(const int, gSizes[18]);   /* 37D400: size of each FIELD_ type */

/* 14BCF0: CSaveRestoreBuffer_EntityIndexOffset (EntityIndex(EOFFSET)) */
int CSaveRestoreBuffer_EntityIndexOffset(void *self, int eoLookup)
{
    return CSaveRestoreBuffer_EntityIndex(self, g_engfuncs.pfnPEntityOfEntOffset(eoLookup));
}

/* 14BD40: CSaveRestoreBuffer_EntityIndex (EntityIndex(edict_t *)) */
int CSaveRestoreBuffer_EntityIndex(void *self, edict_t *pentLookup)
{
    SAVERESTOREDATA *data = ((CSave *)self)->m_pdata;
    if (!data || !pentLookup) return -1;
    for (int i = 0; i < data->tableCount; i++)
        if (data->pTable[i].pent == pentLookup) return i;
    return -1;
}

/* 14BD80: CSaveRestoreBuffer_EntityFromIndex */
edict_t *CSaveRestoreBuffer_EntityFromIndex(void *self, int entityIndex)
{
    SAVERESTOREDATA *data = ((CSave *)self)->m_pdata;
    if (!data || entityIndex < 0) return NULL;
    for (int i = 0; i < data->tableCount; i++)
        if (data->pTable[i].id == entityIndex) return data->pTable[i].pent;
    return NULL;
}

static unsigned HashString(const char *pszToken)
{
    unsigned hash = 0;
    while (*pszToken) hash = (hash >> 4 | hash << 28) ^ *(const signed char *)pszToken++;
    return hash;
}

/* 14BDB0: CSaveRestoreBuffer_TokenHash */
int CSaveRestoreBuffer_TokenHash(void *self, const char *pszToken)
{
    SAVERESTOREDATA *data = ((CSave *)self)->m_pdata;
    unsigned short hash = HashString(pszToken) % (unsigned)data->tokenCount;
    for (int i = 0; i < data->tokenCount; i++) {
        int index = hash + i;
        if (index >= data->tokenCount) index -= data->tokenCount;
        if (!data->pTokens[index] || strcmp_(pszToken, data->pTokens[index]) == 0) {
            data->pTokens[index] = pszToken;
            return (unsigned short)index;
        }
    }
    /* token hash table full */
    g_engfuncs.pfnAlertMessage(AT_ERROR, "CSaveRestoreBuffer :: TokenHash() is COMPLETELY FULL!");
    return 0;
}

static void BufferHeader(CSave *self, const char *pname, int size)
{
    short hashvalue = CSaveRestoreBuffer_TokenHash(self, pname);
    if (size > 1 << (sizeof(short) * 8))
        g_engfuncs.pfnAlertMessage(AT_ERROR, "CSave :: BufferHeader() size parameter exceeds 'short'!");
    CSave_BufferData(self, &size, sizeof(short));
    CSave_BufferData(self, &hashvalue, sizeof(short));
}

/* 14BEC0: CSave_WriteTime (times are saved relative to the save time) */
void CSave_WriteTime(CSave *self, const char *pname, const float *data, int count)
{
    BufferHeader(self, pname, sizeof(float) * count);
    for (int i = 0; i < count; i++) {
        float tmp = data[i];
        if (self->m_pdata) tmp = (xreal)data[i] - self->m_pdata->time;
        CSave_BufferData(self, &tmp, sizeof(float));
    }
}

/* 14BF90: CSave_WriteString */
void CSave_WriteString(CSave *self, const char *pname, const string_t *stringId, int count)
{
    int size = 0;
    for (int i = 0; i < count; i++) size += strlen_(STRING(stringId[i])) + 1;
    BufferHeader(self, pname, size);
    for (int i = 0; i < count; i++) {
        const char *pString = STRING(stringId[i]);
        CSave_BufferData(self, pString, strlen_(pString) + 1);
    }
}

/* 14C110: CSave_WriteVector */
void CSave_WriteVector(CSave *self, const char *pname, const float *value, int count)
{
    BufferHeader(self, pname, sizeof(vec3_t) * count);
    CSave_BufferData(self, value, sizeof(vec3_t) * count);
}

/* 14C180: CSave_WritePositionVector (positions are saved relative to the landmark) */
void CSave_WritePositionVector(CSave *self, const char *pname, const float *value, int count)
{
    BufferHeader(self, pname, sizeof(vec3_t) * count);
    for (int i = 0; i < count; i++) {
        float tmp[3];
        SetVec(tmp, value);
        if (self->m_pdata && self->m_pdata->fUseLandmark)
            for (int j = 0; j < 3; j++) tmp[j] = (xreal)tmp[j] - self->m_pdata->vecLandmarkOffset[j];
        CSave_BufferData(self, tmp, sizeof(vec3_t));
        value += 3;
    }
}

/* 14C2C0: CSave_WriteFunction (function pointers are saved by name) */
void CSave_WriteFunction(CSave *self, const char *pname, void **data)
{
    const char *functionName = g_bClientPrediction ? "func" : g_engfuncs.pfnNameForFunction((unsigned)*data);
    if (functionName) CSave_BufferField(self, pname, strlen_(functionName) + 1, functionName);
    else g_engfuncs.pfnAlertMessage(AT_ERROR, "Invalid function pointer in entity!");
}

static int DataEmpty(const char *pdata, int size)
{
    for (int i = 0; i < size; i++)
        if (pdata[i]) return FALSE;
    return TRUE;
}

/* 14C430: CSave_WriteFields */
int CSave_WriteFields(CSave *self, const char *pname, void *pBaseData, TYPEDESCRIPTION *pFields, int fieldCount)
{
    enum { MAX_ENTITYARRAY = 64 };
    int entityArray[MAX_ENTITYARRAY];
    /* precalculate the number of empty fields */
    int emptyCount = 0;
    for (int i = 0; i < fieldCount; i++)
        if (DataEmpty((char *)pBaseData + pFields[i].fieldOffset, pFields[i].fieldSize * gSizes[pFields[i].fieldType])) emptyCount++;
    /* empty fields will not be written, write out the actual number of fields to be written */
    int actualCount = fieldCount - emptyCount;
    BufferHeader(self, pname, sizeof(int));
    CSave_BufferData(self, &actualCount, sizeof(int));
    for (int i = 0; i < fieldCount; i++) {
        TYPEDESCRIPTION *pTest = &pFields[i];
        void *pOutputData = (char *)pBaseData + pTest->fieldOffset;
        if (DataEmpty(pOutputData, pTest->fieldSize * gSizes[pTest->fieldType])) continue;   /* UNDONE: must we do this twice? */
        switch (pTest->fieldType) {
        case FIELD_FLOAT:
        case FIELD_INTEGER:
        case FIELD_BOOLEAN:
            CSave_BufferField(self, pTest->fieldName, sizeof(int) * pTest->fieldSize, pOutputData);
            break;
        case FIELD_TIME:
            CSave_WriteTime(self, pTest->fieldName, pOutputData, pTest->fieldSize);
            break;
        case FIELD_MODELNAME:
        case FIELD_SOUNDNAME:
        case FIELD_STRING:
            CSave_WriteString(self, pTest->fieldName, pOutputData, pTest->fieldSize);
            break;
        case FIELD_CLASSPTR:
        case FIELD_EVARS:
        case FIELD_EDICT:
        case FIELD_ENTITY:
        case FIELD_EHANDLE:
            if (pTest->fieldSize > MAX_ENTITYARRAY)
                g_engfuncs.pfnAlertMessage(AT_ERROR, "Can't save more than %d entities in an array!!!\n", MAX_ENTITYARRAY);
            for (int j = 0; j < pTest->fieldSize; j++) {
                entvars_t *pev;
                CBaseEntity *pEntity;
                int *data = (int *)pOutputData + j;
                switch (pTest->fieldType) {
                case FIELD_EVARS:
                    pev = *(entvars_t **)data;
                    entityArray[j] = pev ? CSaveRestoreBuffer_EntityIndex(self, ENT(pev)) : -1;
                    break;
                case FIELD_CLASSPTR:
                    pEntity = *(CBaseEntity **)data;
                    entityArray[j] = pEntity && pEntity->pev ? CSaveRestoreBuffer_EntityIndex(self, ENT(pEntity->pev)) : -1;
                    break;
                case FIELD_EDICT:
                    entityArray[j] = CSaveRestoreBuffer_EntityIndex(self, *(edict_t **)data);
                    break;
                case FIELD_ENTITY:
                    entityArray[j] = CSaveRestoreBuffer_EntityIndexOffset(self, *data);
                    break;
                case FIELD_EHANDLE:
                    pEntity = EHANDLE_Get((EHANDLE *)pOutputData + j);
                    entityArray[j] = pEntity && pEntity->pev ? CSaveRestoreBuffer_EntityIndex(self, ENT(pEntity->pev)) : -1;
                    break;
                }
            }
            BufferHeader(self, pTest->fieldName, sizeof(int) * pTest->fieldSize);
            CSave_BufferData(self, entityArray, sizeof(int) * pTest->fieldSize);
            break;
        case FIELD_POSITION_VECTOR:
            CSave_WritePositionVector(self, pTest->fieldName, pOutputData, pTest->fieldSize);
            break;
        case FIELD_VECTOR:
            CSave_WriteVector(self, pTest->fieldName, pOutputData, pTest->fieldSize);
            break;
        case FIELD_SHORT:
            CSave_BufferField(self, pTest->fieldName, sizeof(short) * pTest->fieldSize, pOutputData);
            break;
        case FIELD_CHARACTER:
            CSave_BufferField(self, pTest->fieldName, pTest->fieldSize, pOutputData);
            break;
        case FIELD_FUNCTION:
            CSave_WriteFunction(self, pTest->fieldName, pOutputData);
            break;
        case FIELD_POINTER:   /* for now, just write the address out, we're not going to change memory while doing this yet! */
            CSave_BufferField(self, pTest->fieldName, sizeof(int) * pTest->fieldSize, pOutputData);
            break;
        default:
            g_engfuncs.pfnAlertMessage(AT_ERROR, "Bad field type\n");
        }
    }
    return TRUE;
}

/* 14C8C0: CSave_BufferField */
void CSave_BufferField(CSave *self, const char *pname, int size, const void *pdata)
{
    BufferHeader(self, pname, size);
    CSave_BufferData(self, pdata, size);
}

/* 14C920: CSave_BufferData */
void CSave_BufferData(CSave *self, const void *pdata, int size)
{
    SAVERESTOREDATA *data = self->m_pdata;
    if (!data) return;
    if (data->size + size > data->bufferSize) {
        g_engfuncs.pfnAlertMessage(AT_ERROR, "Save/Restore overflow!");
        data->size = data->bufferSize;
        return;
    }
    memcpy(data->pCurrentData, pdata, size);
    data->pCurrentData += size;
    data->size += size;
}

/* 14C980: CRestore_ReadField */
int CRestore_ReadField(CRestore *self, void *pBaseData, TYPEDESCRIPTION *pFields, int fieldCount, int startField, const char *pName, void *pData)
{
    float time = 0, position[3] = { 0, 0, 0 };
    if (self->m_pdata) {
        time = self->m_pdata->time;
        if (self->m_pdata->fUseLandmark) SetVec(position, self->m_pdata->vecLandmarkOffset);
    }
    for (int i = 0; i < fieldCount; i++) {
        int fieldNumber = (i + startField) % fieldCount;
        TYPEDESCRIPTION *pTest = &pFields[fieldNumber];
        if (stricmp(pTest->fieldName, pName)) continue;
        if (self->m_global && (pTest->flags & FTYPEDESC_GLOBAL)) return fieldNumber;
        for (int j = 0; j < pTest->fieldSize; j++) {
            void *pOutputData = (char *)pBaseData + pTest->fieldOffset + j * gSizes[pTest->fieldType];
            void *pInputData = (char *)pData + j * gSizes[pTest->fieldType];
            float *out = pOutputData, *in = pInputData;
            const char *pString;
            edict_t *pent;
            CBaseEntity *pEntity;
            EHANDLE *pHandle;
            switch (pTest->fieldType) {
            case FIELD_TIME:
                *out = (xreal)time + *in;   /* re-base time variables */
                break;
            case FIELD_FLOAT:
                *(int *)out = *(int *)in;
                break;
            case FIELD_MODELNAME:
            case FIELD_SOUNDNAME:
            case FIELD_STRING:
                pString = pData;   /* skip over j strings */
                for (int stringCount = 0; stringCount < j; stringCount++) {
                    while (*pString) pString++;
                    pString++;
                }
                if (strlen_(pString) == 0) {
                    *(int *)out = 0;
                    break;
                }
                string_t string = g_engfuncs.pfnAllocString(pString);
                *(string_t *)out = string;
                if (string && self->m_precache && !g_bClientPrediction) {
                    if (pTest->fieldType == FIELD_MODELNAME) g_engfuncs.pfnPrecacheModel(STRING(string));
                    else if (pTest->fieldType == FIELD_SOUNDNAME) g_engfuncs.pfnPrecacheSound(STRING(string));
                }
                break;
            case FIELD_EVARS:
                pent = CSaveRestoreBuffer_EntityFromIndex(self, *(int *)in);
                *(entvars_t **)out = pent ? VARS(pent) : NULL;
                break;
            case FIELD_CLASSPTR:
                pent = CSaveRestoreBuffer_EntityFromIndex(self, *(int *)in);
                *(CBaseEntity **)out = pent ? PRIVATE_(pent) : NULL;
                break;
            case FIELD_EDICT:
                *(edict_t **)out = CSaveRestoreBuffer_EntityFromIndex(self, *(int *)in);
                break;
            case FIELD_EHANDLE:
                /* the input elements are ints, the output elements EHANDLEs */
                pHandle = (EHANDLE *)((char *)out + j * (sizeof(EHANDLE) - gSizes[FIELD_EHANDLE]));
                pent = CSaveRestoreBuffer_EntityFromIndex(self, *(int *)in);
                pEntity = pent ? PRIVATE_(pent) : NULL;
                if (pEntity) {
                    edict_t *ed = ENT(pEntity->pev);
                    pHandle->m_pent = ed;
                    if (ed) pHandle->m_serialnumber = ed->serialnumber;
                } else {
                    pHandle->m_pent = NULL;
                    pHandle->m_serialnumber = 0;
                }
                break;
            case FIELD_ENTITY:
                pent = CSaveRestoreBuffer_EntityFromIndex(self, *(int *)in);
                *(int *)out = pent ? g_engfuncs.pfnEntOffsetOfPEntity(pent) : 0;
                break;
            case FIELD_VECTOR:
                SetVec((int *)out, (int *)in);
                break;
            case FIELD_POSITION_VECTOR:
                for (int k = 0; k < 3; k++) out[k] = (xreal)position[k] + in[k];
                break;
            case FIELD_BOOLEAN:
            case FIELD_INTEGER:
            case FIELD_POINTER:
                *(int *)out = *(int *)in;
                break;
            case FIELD_SHORT:
                *(short *)out = *(short *)in;
                break;
            case FIELD_CHARACTER:
                *(char *)out = *(char *)in;
                break;
            case FIELD_FUNCTION:
                pString = pInputData;
                *(int *)out = strlen_(pString) ? g_engfuncs.pfnFunctionFromName(pString) : 0;
                break;
            default:
                g_engfuncs.pfnAlertMessage(AT_ERROR, "Bad field type\n");
            }
        }
        return fieldNumber;
    }
    return -1;
}

static void BufferRewind(CRestore *self, int size)
{
    SAVERESTOREDATA *data = self->m_pdata;
    if (!data) return;
    if (data->size < size) size = data->size;
    data->pCurrentData -= size;
    data->size -= size;
}

static int ReadShort(CRestore *self) { short tmp = 0; CRestore_BufferReadBytes(self, (char *)&tmp, sizeof(short)); return tmp; }
static int ReadInt(CRestore *self) { int tmp = 0; CRestore_BufferReadBytes(self, (char *)&tmp, sizeof(int)); return tmp; }

/* 14CD10: CRestore_ReadFields */
int CRestore_ReadFields(CRestore *self, const char *pname, void *pBaseData, TYPEDESCRIPTION *pFields, int fieldCount)
{
    ReadShort(self);   /* size of the field count: sizeof(int) */
    short token = ReadShort(self);
    if (token != (short)CSaveRestoreBuffer_TokenHash(self, pname)) {   /* check the struct name */
        BufferRewind(self, 2 * sizeof(short));
        return FALSE;
    }
    int fileCount = ReadInt(self);   /* field count */
    int lastField = 0;               /* make searches faster, most data is read/written in the same order */
    for (unsigned short i = 0; i < fieldCount; i++) {
        /* don't clear global fields */
        if (self->m_global && (pFields[i].flags & FTYPEDESC_GLOBAL)) continue;
        memset((char *)pBaseData + pFields[i].fieldOffset, 0, pFields[i].fieldSize * gSizes[pFields[i].fieldType]);
    }
    for (unsigned short i = 0; i < fileCount; i++) {
        unsigned short size = ReadShort(self), fieldToken = ReadShort(self);
        char *pData = self->m_pdata ? self->m_pdata->pCurrentData : NULL;
        CRestore_BufferReadBytes(self, NULL, size);
        lastField = CRestore_ReadField(self, pBaseData, pFields, fieldCount, lastField, self->m_pdata->pTokens[fieldToken], pData);
        lastField++;
    }
    return TRUE;
}

/* 14CF40: CRestore_BufferReadBytes (pOutput NULL: skip) */
void CRestore_BufferReadBytes(CRestore *self, char *pOutput, int size)
{
    SAVERESTOREDATA *data = self->m_pdata;
    if (!data || data->pCurrentData - data->pBaseData >= data->bufferSize) return;
    if (data->size + size > data->bufferSize) {
        g_engfuncs.pfnAlertMessage(AT_ERROR, "Restore overflow!");
        data->size = data->bufferSize;
        return;
    }
    if (pOutput) memcpy(pOutput, data->pCurrentData, size);
    data->pCurrentData += size;
    data->size += size;
}
