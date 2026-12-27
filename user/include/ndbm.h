/* petite base de paires cle-valeur ; format propre a ce systeme (fichiers nom.dir et nom.pag) */
#ifndef NDBM_H
#define NDBM_H
#include "libc.h"
typedef struct { void *dptr; size_t dsize; } datum;
typedef struct __dbm DBM;
#define DBM_INSERT 0
#define DBM_REPLACE 1
DBM *dbm_open(const char *, int, mode_t);
void dbm_close(DBM *);
datum dbm_fetch(DBM *, datum), dbm_firstkey(DBM *), dbm_nextkey(DBM *);
int dbm_store(DBM *, datum, datum, int), dbm_delete(DBM *, datum), dbm_error(DBM *), dbm_clearerr(DBM *);
#endif
