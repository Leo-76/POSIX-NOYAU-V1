int iswblank(wint_t c) { if (__loc_cat[LC_CTYPE]) return __loc_est(c, LOC_BLANK); return c == ' ' || c == '\t'; }
