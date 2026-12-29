size_t strxfrm(char *d, const char *s, size_t n)
{
    const struct locale_chargee *l = __loc_cat[LC_COLLATE];
    if (!l || !l->e.niveaux) { size_t k = strlen(s); if (n) { strncpy(d, s, n - 1); d[n - 1] = 0; } return k; }
    size_t k = 0;
#define MET(c) do { if (k + 1 < n) d[k] = (c); k++; } while (0)
    for (unsigned niveau = 0; niveau < l->e.niveaux; niveau++) {
        for (const char *p = s; *p;) {
            unsigned x = loc_poids(&p, niveau);
            if (!x) continue;
            /* cinq chiffres en base 128, decales de 1 : ni zero, ni confusion avec le separateur */
            for (int i = 4; i >= 0; i--) MET((char)(128 + (x >> (7 * i) & 127)));
        }
        MET(1);
    }
    for (const char *p = s; *p; p++) MET(*p);
    if (n) d[k < n ? k : n - 1] = 0;
    return k;
#undef MET
}
