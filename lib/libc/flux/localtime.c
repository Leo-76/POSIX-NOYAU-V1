struct tm *localtime(const time_t *t) { tzset(); eclate(*t + decalage, &tm_commun); return &tm_commun; }
