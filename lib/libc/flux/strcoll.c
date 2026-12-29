/* ordre de LC_COLLATE : un poids par niveau et par caractere */
static unsigned loc_poids(const char **s, int niveau)
{
    wchar_t w = (unsigned char)**s;
    size_t n = 1;
    if (__loc_utf8()) {
        mbstate_t e = { 0, 0 };
        size_t r = mbrtowc(&w, *s, strnlen(*s, 4), &e);
        if (r != (size_t)-1 && r != (size_t)-2 && r) n = r; else w = (unsigned char)**s;
    }
    *s += n;
    const struct loc_car *c = __loc_car(LC_COLLATE, w);
    if (c && c->poids[niveau] != ~0U) return c->poids[niveau];
    return __loc_cat[LC_COLLATE]->e.indefini + (unsigned)w;
}
int strcoll(const char *a, const char *b)
{
    const struct locale_chargee *l = __loc_cat[LC_COLLATE];
    if (!l || !l->e.niveaux) return strcmp(a, b);
    for (unsigned niveau = 0; niveau < l->e.niveaux; niveau++) {
        const char *p = a, *q = b;
        for (;;) {
            unsigned x = 0, y = 0;                      /* un poids nul : caractere ignore a ce niveau */
            while (*p && !x) x = loc_poids(&p, niveau);
            while (*q && !y) y = loc_poids(&q, niveau);
            if (x != y) return x < y ? -1 : 1;
            if (!x) break;
        }
    }
    return strcmp(a, b);
}
