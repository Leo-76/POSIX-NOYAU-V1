int ispunct(int c) { if (__loc_cat[LC_CTYPE]) return (unsigned)c < (__loc_utf8() ? 128U : 256U) && __loc_est(c, LOC_PUNCT); return isgraph(c) && !isalnum(c); }
