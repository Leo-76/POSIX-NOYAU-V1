datum dbm_firstkey(DBM *b) { b->parcours = 0; return dbm_nextkey(b); }
