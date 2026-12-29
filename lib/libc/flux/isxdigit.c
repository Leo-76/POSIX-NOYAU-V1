int isxdigit(int c) { if (__loc_cat[LC_CTYPE]) return (unsigned)c < (__loc_utf8() ? 128U : 256U) && __loc_est(c, LOC_XDIGIT); return isdigit(c) || ((c | 32) >= 'a' && (c | 32) <= 'f'); }
