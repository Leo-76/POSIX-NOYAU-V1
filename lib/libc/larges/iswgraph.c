int iswgraph(wint_t c) { if (__loc_cat[LC_CTYPE]) return __loc_est(c, LOC_GRAPH); return c > 32 && c < 127; }
