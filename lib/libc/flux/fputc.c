int fputc(int c, FILE *f) { char x = (char)c; return fwrite(&x, 1, 1, f) == 1 ? (u8)x : EOF; }
