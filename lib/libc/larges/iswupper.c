/* ---------- classes : locale C, rien au-dela de 127 ---------- */
static int haut(wint_t c) { return c >= 'A' && c <= 'Z'; }
static int bas(wint_t c) { return c >= 'a' && c <= 'z'; }
int iswupper(wint_t c) { return haut(c); }
