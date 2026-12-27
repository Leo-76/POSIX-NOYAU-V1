struct tm *localtime_r(const time_t *t, struct tm *r) { tzset(); eclate(*t + decalage, r); return r; }
