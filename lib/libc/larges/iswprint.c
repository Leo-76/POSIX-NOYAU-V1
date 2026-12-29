int iswprint(wint_t c) { if (__loc_cat[LC_CTYPE]) return __loc_est(c, LOC_PRINT); return c >= 32 && c < 127; }
