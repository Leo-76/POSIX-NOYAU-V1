ssize_t getline(char **restrict ligne, size_t *restrict n, FILE *restrict f) { return getdelim(ligne, n, '\n', f); }
