int ungetc(int c, FILE *f) { if (c == EOF || f->retour != EOF) return EOF; f->retour = (u8)c; f->fin = 0; return (u8)c; }
