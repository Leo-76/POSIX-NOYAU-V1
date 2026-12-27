/* les demandes de delai $<..> sont omises : les terminaux pris en charge n'en ont pas besoin */
int tputs(const char *s, int lignes, int (*ecrit)(int))
{
    if (!s || s == (char *)-1) return ERR;
    while (*s) {
        if (s[0] == '$' && s[1] == '<') { const char *f = strchr(s, '>'); if (f) { s = f + 1; continue; } }
        unsigned char c = *s++;
        ecrit(c == 128 ? 0 : c);
    }
    return OK;
}
