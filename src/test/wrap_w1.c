/* wrap_w1.c: test-only wrappers that store an x87 (st0) result in memory, for difftest */
struct edict_s;
long double SV_RecursiveWaterLevel(const float *center, float out, float in, int count);
long double SV_Submerged(struct edict_s *ent);
void t_SV_RecursiveWaterLevel(const float *center, float out, float in, int count, long double *r) { *r = SV_RecursiveWaterLevel(center, out, in, count); }
void t_SV_Submerged(struct edict_s *ent, long double *r) { *r = SV_Submerged(ent); }
