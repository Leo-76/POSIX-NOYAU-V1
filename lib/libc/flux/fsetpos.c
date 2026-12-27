int fsetpos(FILE *f, const fpos_t *p) { return fseek(f, *p, SEEK_SET); }
