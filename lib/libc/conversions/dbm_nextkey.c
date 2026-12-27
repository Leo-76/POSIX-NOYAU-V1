datum dbm_nextkey(DBM *b) { return b->parcours < b->n ? b->p[b->parcours++].c : (datum){ NULL, 0 }; }
