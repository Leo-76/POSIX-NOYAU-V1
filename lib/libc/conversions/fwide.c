/* ---------- flux larges : un caractere vaut un octet ---------- */
int fwide(FILE *f, int mode) { (void)f; return mode > 0 ? 1 : mode < 0 ? -1 : 0; }      /* pas d'orientation memorisee */
