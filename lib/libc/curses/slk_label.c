char *slk_label(int n) { static char b[9]; if (n < 1 || n > 8) return NULL; snprintf(b, sizeof b, "%s", slk_texte[n - 1]); return b; }
