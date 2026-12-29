wint_t towlower(wint_t c) { if (__loc_cat[LC_CTYPE]) { const struct loc_car *x = __loc_car(LC_CTYPE, c); return x && x->minuscule ? x->minuscule : c; } return haut(c) ? c + 32 : c; }
