static void (*fins[16])(void); static int nfins;
int atexit(void (*f)(void)) { if (nfins == 16) return -1; fins[nfins++] = f; return 0; }
