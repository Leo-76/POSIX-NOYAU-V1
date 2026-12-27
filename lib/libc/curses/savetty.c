int savetty(void) { return tcgetattr(E->e, &E->garde) ? ERR : OK; }
