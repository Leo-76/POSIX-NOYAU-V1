int iscntrl(int c) { if (__loc_cat[LC_CTYPE]) return (unsigned)c < (__loc_utf8() ? 128U : 256U) && __loc_est(c, LOC_CNTRL); return (c >= 0 && c < 32) || c == 127; }
