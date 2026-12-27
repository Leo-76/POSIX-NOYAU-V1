int __ti_compile(TERMINAL *t, const char *dossier)
{
    for (const char *p = t->noms; p; ) {
        const char *b = strchr(p, '|');
        char nom[64], ch[256];
        snprintf(nom, sizeof nom, "%.*s", b ? (int)(b - p) : (int)strlen(p), p);
        int dernier_avec_blanc = !b && strchr(nom, ' ');          /* le dernier nom est un libelle */
        if (*nom && !strchr(nom, '/') && !dernier_avec_blanc) {
            mkdir(dossier, 0755);
            snprintf(ch, sizeof ch, "%s/%c", dossier, nom[0]);
            mkdir(ch, 0755);
            snprintf(ch, sizeof ch, "%s/%c/%s", dossier, nom[0], nom);
            int f = open(ch, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (f < 0) return -1;
            int bon = write(f, "NTI1", 4) == 4 && write(f, t->noms, strlen(t->noms) + 1) > 0;
            for (int i = 0; i < t->n && bon; i++) {
                if (t->c[i].type == '@') continue;
                bon = write(f, &t->c[i].type, 1) == 1 && write(f, t->c[i].nom, strlen(t->c[i].nom) + 1) > 0
                    && write(f, t->c[i].valeur, strlen(t->c[i].valeur) + 1) > 0;
            }
            if (close(f) || !bon) return -1;
        }
        p = b ? b + 1 : NULL;
    }
    return 0;
}
