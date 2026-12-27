int iswctype(wint_t c, wctype_t t) { return t >= 1 && t <= 12 ? classes[t - 1](c) : 0; }
