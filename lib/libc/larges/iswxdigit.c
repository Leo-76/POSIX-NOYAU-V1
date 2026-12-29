int iswxdigit(wint_t c) { if (__loc_cat[LC_CTYPE]) return __loc_est(c, LOC_XDIGIT); return iswdigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }
