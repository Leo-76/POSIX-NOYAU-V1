static Mot *ouvre_inclus(Mot *m, int *trouve)
{
    char nom[512], chemin[1024];
    int local = 0;
    Mot *l = ligne_de(m);
    if (l->genre != T_CHAINE && !est(l, "<")) l = expanse_liste(l);
    if (l->genre == T_CHAINE) { snprintf(nom, sizeof nom, "%.*s", (int)strlen(l->t) - 2, l->t + 1); local = 1; }
    else if (est(l, "<")) {
        Mot *q = l->s;
        while (q->genre != T_FIN && !est(q, ">")) q = q->s;
        if (q->genre == T_FIN) ERR_MOT(m, "> manquant");
        snprintf(nom, sizeof nom, "%s", texte_de(l->s, q));
    } else ERR_MOT(m, "#include : nom attendu");
    char *src = NULL;
    *trouve = 1;
    if (local && nom[0] != '/') {
        const char *b = strrchr(m->fichier, '/');
        if (b) snprintf(chemin, sizeof chemin, "%.*s/%s", (int)(b - m->fichier), m->fichier, nom);
        else snprintf(chemin, sizeof chemin, "%s", nom);
        src = lit_fichier(chemin);
    }
    if (!src && nom[0] == '/') snprintf(chemin, sizeof chemin, "%s", nom), src = lit_fichier(chemin);
    for (int i = 0; !src && i < nchemins; i++) snprintf(chemin, sizeof chemin, "%s/%s", chemins[i], nom), src = lit_fichier(chemin);
    if (!src) ERR_MOT(m, "en-tete introuvable : %s", nom);
    return decoupe(copie(chemin, strlen(chemin)), src);
}
