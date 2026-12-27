int wctob(wint_t c) { return c <= 255 ? (int)c : EOF; }
