/* ---------- classes : locale C, rien au-dela de 127 ---------- */
static int haut(wint_t c) { return c >= 'A' && c <= 'Z'; }
static int bas(wint_t c) { return c >= 'a' && c <= 'z'; }
int iswupper(wint_t c) { if (__loc_cat[LC_CTYPE]) return __loc_est(c, LOC_UPPER); return haut(c); }
