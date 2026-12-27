static void (*rapides[32])(void);
static int nrapides;
int at_quick_exit(void (*f)(void)) { if (nrapides >= 32) return -1; rapides[nrapides++] = f; return 0; }
