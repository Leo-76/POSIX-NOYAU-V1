int iswspace(wint_t c) { if (__loc_cat[LC_CTYPE]) return __loc_est(c, LOC_SPACE); return c == ' ' || (c >= '\t' && c <= '\r'); }
