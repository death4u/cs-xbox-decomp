#ifndef EXPORT_TABLE_C2_H
#define EXPORT_TABLE_C2_H
StdTree *ExportTable_Get(void);
void *GetDispatch(const char *name);
NameMapResult *ExportTable_Insert(StdTree *self, const NameMapPair *value, NameMapResult *result);
#endif
