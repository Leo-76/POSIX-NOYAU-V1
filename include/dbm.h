/* La base de donnees de la V7, une seule a la fois, posee sur <ndbm.h> */
#ifndef DBM_H
#define DBM_H
#include "ndbm.h"
int dbminit(const char *nom);
datum fetch(datum cle);
int store(datum cle, datum contenu);
int delete(datum cle);
datum firstkey(void);
datum nextkey(datum cle);
void dbmclose(void);
#endif
