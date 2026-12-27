static TERMINAL *lit_compile(const char *dossier, const char *nom)
{
    char ch[256];
    snprintf(ch, sizeof ch, "%s/%c/%s", dossier, nom[0], nom);
    return __ti_lit_compile(ch);
}
const char *__ti_source;
int __ti_environnement = 1;                 /* use_env() */
/* l'entree "nom" du fichier source en cours */
static TERMINAL *dans_la_source(const char *nom)
{
    static int profondeur;
    for (const char *p = __ti_source; p && *p; ) {
        if (*p != ' ' && *p != '\t' && *p != '#' && *p != '\n') {
            const char *v = strchr(p, ',');
            char noms[256];
            if (!v) break;
            snprintf(noms, sizeof noms, "%.*s", (int)(v - p), p);
            if (porte_le_nom(noms, nom)) {
                int faute; const char *s;
                if (profondeur > 16) return NULL;
                profondeur++;
                TERMINAL *t = __ti_analyse(p, &s, &faute);
                profondeur--;
                return t;
            }
        }
        while (*p && *p != '\n') p++;
        if (*p) p++;
    }
    return NULL;
}
TERMINAL *__ti_charge(const char *nom)
{
    TERMINAL *t = NULL;
    const char *d = getenv("TERMINFO");
    if (!*nom || strchr(nom, '/')) return NULL;
    if (__ti_source && (t = dans_la_source(nom))) return t;
    if (d) t = lit_compile(d, nom);
    if (!t) t = lit_compile("/usr/share/terminfo", nom);
    for (const char *p = integres; !t && *p; ) {
        const char *fin = strchr(p, '\n'), *virgule = strchr(p, ',');
        char noms[128], *une;
        snprintf(noms, sizeof noms, "%.*s", (int)(virgule - p), p);
        if (porte_le_nom(noms, nom)) { int faute; const char *s; une = strndup(p, fin - p + 1); t = __ti_analyse(une, &s, &faute); free(une); break; }
        p = fin + 1;
    }
    return t;
}
