int fgetpos(FILE *f, fpos_t *p) { return (*p = ftell(f)) < 0 ? -1 : 0; }
