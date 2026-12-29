int isgraph(int c) { if (__loc_cat[LC_CTYPE]) return (unsigned)c < (__loc_utf8() ? 128U : 256U) && __loc_est(c, LOC_GRAPH); return c > 32 && c < 127; }
