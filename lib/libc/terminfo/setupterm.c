static void regle_nombre(const char *nom, int v)
{
    char b[16];
    snprintf(b, sizeof b, "%d", v);
    struct capacite *c = cherche(nom);
    if (c) { free(c->valeur); c->valeur = strdup(b); c->type = 'n'; } else ajoute(cur_term, 'n', nom, b);
}
int setupterm(char *demande, int fd, int *erreur)
{
    const char *nom = demande;
    if (!nom) nom = getenv("TERM");
    if (!nom || !*nom) nom = "noyau";
    TERMINAL *t = __ti_charge(nom);
    if (!t) {
        if (erreur) { *erreur = 0; return ERR; }
        dprintf(2, "terminal inconnu : %s\n", nom); exit(1);
    }
    t->fd = fd;
    cur_term = t;
    /* la taille annoncee par le terminal, puis LINES et COLUMNS, l'emportent sur la description */
    struct winsize w;
    if (__ti_environnement && !tcgetwinsize(fd, &w) && w.ws_row && w.ws_col) regle_nombre("lines", w.ws_row), regle_nombre("cols", w.ws_col);
    const char *l = __ti_environnement ? getenv("LINES") : NULL, *c = __ti_environnement ? getenv("COLUMNS") : NULL;
    if (l && atoi(l) > 0) regle_nombre("lines", atoi(l));
    if (c && atoi(c) > 0) regle_nombre("cols", atoi(c));
    if (erreur) *erreur = 1;
    return OK;
}
