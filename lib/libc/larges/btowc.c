/* ---------- conversions : un octet par caractere ---------- */
wint_t btowc(int c) { return c == EOF ? WEOF : (wint_t)(unsigned char)c; }
