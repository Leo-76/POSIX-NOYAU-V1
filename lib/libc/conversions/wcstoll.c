/* long, long long et intmax_t ont la meme taille sur cette machine */
long long wcstoll(const wchar_t *s, wchar_t **f, int b) { return wcstol(s, f, b); }
