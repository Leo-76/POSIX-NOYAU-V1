/* ---------- arbres de fichiers : find, du ---------- */
/* parcours de find et du : 0 = liens non suivis (defaut, -P), 1 = -H, 2 = -L */
static int parc_suivre;
static struct { unsigned long dev, ino; } parc_pile[64];
static int parc_etat(const char *chemin, int niveau, struct stat *s)
{
    if ((parc_suivre == 2 || (parc_suivre == 1 && !niveau)) && !stat(chemin, s)) return 0;
    return lstat(chemin, s);
}
/* un lien suivi peut remonter vers un ancetre : ne pas tourner en rond */
static int parc_entre(const char *chemin, int niveau, const struct stat *s)
{
    if (niveau >= 64) return 0;
    for (int i = 0; i < niveau; i++)
        if (parc_pile[i].dev == s->st_dev && parc_pile[i].ino == s->st_ino) { dprintf(2, "%s: boucle de liens symboliques\n", chemin); erreur = 1; return 0; }
    parc_pile[niveau].dev = s->st_dev; parc_pile[niveau].ino = s->st_ino;
    return 1;
}
static void find_dans(const char *chemin, const char *nom, int type, char **exec, int nexec, int niveau)
{
    struct stat s;
    if (parc_etat(chemin, niveau, &s)) { echec(chemin); return; }
    const char *base = strrchr(chemin, '/'); base = base && base[1] ? base + 1 : chemin;
    if ((!nom || !fnmatch(nom, base, 0)) && (!type || (type == 'f' ? S_ISREG(s.st_mode) : type == 'd' ? S_ISDIR(s.st_mode) : type == 'p' ? S_ISFIFO(s.st_mode) : type == 'l' ? S_ISLNK(s.st_mode) : S_ISCHR(s.st_mode)))) {
        if (!exec) puts(chemin);
        else {
            char *v[32]; int k = 0;
            for (; k < nexec && k < 31; k++) v[k] = strcmp(exec[k], "{}") ? exec[k] : (char *)chemin;
            v[k] = 0;
            fflush(stdout);
            if (!fork()) { execvp(v[0], v); echec(v[0]); _exit(127); }
            wait(0);
        }
    }
    if (!S_ISDIR(s.st_mode) || !parc_entre(chemin, niveau, &s)) return;
    DIR *d = opendir(chemin);
    if (!d) { echec(chemin); return; }
    struct lignes t = { 0 }; struct dirent *e;
    while ((e = readdir(d))) if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) {
        char p[PATH_MAX];
        snprintf(p, sizeof p, "%s%s%s", chemin, chemin[strlen(chemin) - 1] == '/' ? "" : "/", e->d_name);
        if (t.n == t.cap) { t.cap = t.cap * 2 + 16; t.v = realloc(t.v, t.cap * sizeof *t.v); }
        t.v[t.n++] = strdup(p);
    }
    closedir(d);
    for (int i = 0; i < t.n; i++) { find_dans(t.v[i], nom, type, exec, nexec, niveau + 1); free(t.v[i]); }
    free(t.v);
}
static int fait_find(int ac, char **av)
{
    int i = 1, debut = 1, type = 0, nexec = 0; const char *nom = NULL; char **exec = NULL;
    for (; i < ac && (!strcmp(av[i], "-H") || !strcmp(av[i], "-L") || !strcmp(av[i], "-P")); i++)
        parc_suivre = av[i][1] == 'H' ? 1 : av[i][1] == 'L' ? 2 : 0;
    debut = i;
    while (i < ac && av[i][0] != '-') i++;
    int fin = i;
    for (; i < ac; i++) {
        if (!strcmp(av[i], "-name") && i + 1 < ac) nom = av[++i];
        else if (!strcmp(av[i], "-type") && i + 1 < ac) type = av[++i][0];
        else if (!strcmp(av[i], "-print")) { }
        else if (!strcmp(av[i], "-exec")) { exec = av + ++i; while (i < ac && strcmp(av[i], ";")) i++, nexec++; }
        else { dprintf(2, "find: %s non pris en charge\n", av[i]); return 2; }
    }
    if (fin == debut) find_dans(".", nom, type, exec, nexec, 0);
    for (int k = debut; k < fin; k++) find_dans(av[k], nom, type, exec, nexec, 0);
    return erreur;
}
