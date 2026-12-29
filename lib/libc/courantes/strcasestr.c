char *strcasestr(const char *texte, const char *motif)
{
    size_t n = strlen(motif);
    for (;; texte++) {
        if (!strncasecmp(texte, motif, n)) return (char *)texte;
        if (!*texte) return NULL;
    }
}
