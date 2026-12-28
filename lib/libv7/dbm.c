#include <dbm.h>

static DBM *base;

int dbminit(const char *nom)
{
    dbmclose();
    base = dbm_open(nom, O_RDWR | O_CREAT, 0644);
    return base ? 0 : -1;
}
void dbmclose(void) { if (base) dbm_close(base), base = NULL; }
datum fetch(datum cle) { datum rien = { NULL, 0 }; return base ? dbm_fetch(base, cle) : rien; }
int store(datum cle, datum v) { return base ? dbm_store(base, cle, v, DBM_REPLACE) : -1; }
int delete(datum cle) { return base ? dbm_delete(base, cle) : -1; }
datum firstkey(void) { datum rien = { NULL, 0 }; return base ? dbm_firstkey(base) : rien; }
datum nextkey(datum cle) { (void)cle; datum rien = { NULL, 0 }; return base ? dbm_nextkey(base) : rien; }
