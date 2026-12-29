wint_t towupper(wint_t c) { if (__loc_cat[LC_CTYPE]) { const struct loc_car *x = __loc_car(LC_CTYPE, c); return x && x->majuscule ? x->majuscule : c; } return bas(c) ? c - 32 : c; }
