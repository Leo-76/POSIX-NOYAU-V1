int toupper(int c) {
    if (__loc_cat[LC_CTYPE]) {
        const struct loc_car *x = (unsigned)c < (__loc_utf8() ? 128U : 256U) ? __loc_car(LC_CTYPE, c) : NULL;
        return x && x->majuscule && x->majuscule < 256 ? (int)x->majuscule : c;
    }
    return islower(c) ? c - 32 : c; }
