int iswalpha(wint_t c) { if (__loc_cat[LC_CTYPE]) return __loc_est(c, LOC_ALPHA); return haut(c) || bas(c); }
