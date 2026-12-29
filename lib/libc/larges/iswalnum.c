int iswalnum(wint_t c) { if (__loc_cat[LC_CTYPE]) return __loc_est(c, LOC_ALNUM); return iswalpha(c) || iswdigit(c); }
