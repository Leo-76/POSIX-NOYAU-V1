int iswpunct(wint_t c) { if (__loc_cat[LC_CTYPE]) return __loc_est(c, LOC_PUNCT); return iswgraph(c) && !iswalnum(c); }
