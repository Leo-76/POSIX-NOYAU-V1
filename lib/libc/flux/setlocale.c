/* setlocale : la locale POSIX est integree ; les autres sont les fichiers ecrits par localedef */
static const struct locale_chargee *loc_lit(const char *nom)
{
    static struct locale_chargee *chargees[8];
    static int n;
    for (int i = 0; i < n; i++) if (!strcmp(chargees[i]->nom, nom)) return chargees[i];
    char chemin[PATH_MAX];
    if (n == 8 || strlen(nom) >= sizeof chargees[0]->nom) return NULL;
    if (strchr(nom, '/')) snprintf(chemin, sizeof chemin, "%s", nom);
    else snprintf(chemin, sizeof chemin, "%s/%s/locale", LOC_DOSSIER, nom);
    int f = open(chemin, O_RDONLY);
    if (f < 0) return NULL;
    struct locale_chargee *l = malloc(sizeof *l);
    struct stat s;
    char *d = NULL;
    size_t tc;
    if (!l || fstat(f, &s) || read(f, &l->e, sizeof l->e) != sizeof l->e || memcmp(l->e.magie, LOC_MAGIE, 4)) goto faux;
    tc = l->e.ncar * sizeof(struct loc_car);
    if (l->e.ncar > 100000 || l->e.nchaines > 65536 || (size_t)s.st_size != sizeof l->e + tc + l->e.nchaines) goto faux;
    d = malloc(tc + l->e.nchaines + 2);
    if (!d) goto faux;
    for (size_t k = 0; k < tc + l->e.nchaines;) {
        ssize_t r = read(f, d + k, tc + l->e.nchaines - k);
        if (r <= 0) goto faux;
        k += r;
    }
    d[tc + l->e.nchaines] = d[tc + l->e.nchaines + 1] = 0;
    close(f);
    l->car = (const struct loc_car *)d; l->chaines = d + tc;
    strcpy(l->nom, nom);
    return chargees[n++] = l;
faux:
    close(f); free(d); free(l);
    return NULL;
}
const char *__loc_mot(int categorie, const char *mot)
{
    const struct locale_chargee *l = __loc_cat[categorie];
    if (!l) return NULL;
    for (const char *p = l->chaines; p < l->chaines + l->e.nchaines && *p;) {
        const char *v = p + strlen(p) + 1;
        if (!strcmp(p, mot)) return v;
        p = v + strlen(v) + 1;
    }
    return NULL;
}
const char *__loc_element(int categorie, const char *mot, int rang, const char *defaut)
{
    static char t[4][96];
    static int k;
    const char *v = __loc_mot(categorie, mot);
    if (!v) return defaut;
    while (rang-- > 0 && (v = strchr(v, LOC_SEP))) v++;
    if (!v) return defaut;
    char *d = t[k++ & 3];
    size_t n = strcspn(v, "\x1f"); if (n > 95) n = 95;
    memcpy(d, v, n); d[n] = 0;
    return d;
}
size_t __mb_cur_max(void) { return __loc_cat[LC_CTYPE] ? __loc_cat[LC_CTYPE]->e.mbmax : 1; }

static const char *const loc_variables[] = { "LC_ALL", "LC_COLLATE", "LC_CTYPE", "LC_MONETARY", "LC_NUMERIC", "LC_TIME", "LC_MESSAGES" };
static const char *loc_nom(int c) { return __loc_cat[c] ? __loc_cat[c]->nom : "C"; }
/* le nom demande pour une categorie : "" suit LC_ALL, puis LC_xxx, puis LANG */
static const char *loc_demande(int c, const char *l)
{
    if (*l) return l;
    const char *v = getenv("LC_ALL");
    if (!v || !*v) v = getenv(loc_variables[c]);
    if (!v || !*v) v = getenv("LANG");
    return v && *v ? v : "C";
}
char *setlocale(int c, const char *l)
{
    static char compose[6 * 66];
    if (c < LC_ALL || c > LC_MESSAGES) return NULL;
    if (l) {
        const struct locale_chargee *neuf[7];
        const char *reste = strchr(l, ';') ? l : NULL;      /* LC_ALL rendu par un appel precedent */
        if (reste && c != LC_ALL) return NULL;
        for (int k = 1; k <= LC_MESSAGES; k++) {
            neuf[k] = __loc_cat[k];
            if (c != LC_ALL && c != k) continue;
            char morceau[64];
            const char *nom;
            if (reste) {
                size_t n = strcspn(reste, ";");
                if (!n || n >= sizeof morceau) return NULL;
                memcpy(morceau, reste, n); morceau[n] = 0; nom = morceau;
                reste += n + (reste[n] == ';');
            } else nom = loc_demande(k, l);
            if (!strcmp(nom, "C") || !strcmp(nom, "POSIX")) neuf[k] = NULL;
            else if (!(neuf[k] = loc_lit(nom))) return NULL;   /* rien ne change */
        }
        for (int k = 1; k <= LC_MESSAGES; k++) __loc_cat[k] = neuf[k];
        const char *r = __loc_mot(LC_NUMERIC, "decimal_point");
        __radix = r && *r ? *r : '.';
    }
    if (c != LC_ALL) return (char *)loc_nom(c);
    int meme = 1;
    for (int k = 2; k <= LC_MESSAGES; k++) meme &= !strcmp(loc_nom(k), loc_nom(1));
    if (meme) return (char *)loc_nom(1);
    size_t n = 0;
    for (int k = 1; k <= LC_MESSAGES; k++) n += snprintf(compose + n, sizeof compose - n, "%s%s", k > 1 ? ";" : "", loc_nom(k));
    return compose;
}
