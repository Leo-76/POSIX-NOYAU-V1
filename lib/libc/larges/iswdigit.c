int iswdigit(wint_t c) { if (__loc_cat[LC_CTYPE]) return __loc_est(c, LOC_DIGIT); return c >= '0' && c <= '9'; }
