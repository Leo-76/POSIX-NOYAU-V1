static int du_resume, du_tout, du_kilo, du_meme;
static long du_de(const char *chemin, unsigned long dev, int niveau)
{
    struct stat s;
    if (parc_etat(chemin, niveau, &s)) { echec(chemin); return 0; }
    if (!niveau) dev = s.st_dev;
    else if (du_meme && s.st_dev != dev) return 0;
    long blocs = (s.st_size + 511) / 512;
    if (S_ISDIR(s.st_mode) && parc_entre(chemin, niveau, &s)) {
        DIR *d = opendir(chemin); struct dirent *e;
        while (d && (e = readdir(d))) if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) {
            char p[PATH_MAX]; snprintf(p, sizeof p, "%s/%s", chemin, e->d_name);
            blocs += du_de(p, dev, niveau + 1);
        }
        if (d) closedir(d);
    }
    if (!niveau || (!du_resume && (du_tout || S_ISDIR(s.st_mode))))
        printf("%ld\t%s\n", du_kilo ? (blocs + 1) / 2 : blocs, chemin);
    return blocs;
}

/* ---------- divers ---------- */
static int fait_xargs(int ac, char **av)
{
    int max = 1000, i = 1;
    if (ac > 2 && !strcmp(av[1], "-n")) max = atoi(av[2]), i = 3;
    static char *v[1024]; static char mot[4096]; int base = 0, rendu = 0;
    if (i == ac) v[base++] = "echo"; else for (; i < ac; i++) v[base++] = av[i];
    int c = getchar(), k = base, fait = 0;
    while (c != EOF) {
        while (c != EOF && isspace(c)) c = getchar();
        if (c == EOF) break;
        int n = 0, q = 0;
        for (; c != EOF && (q || !isspace(c)); c = getchar()) {
            if (q) { if (c == q) { q = 0; continue; } }
            else if (c == '\'' || c == '"') { q = c; continue; }
            else if (c == '\\') { if ((c = getchar()) == EOF) break; }
            if (n < (int)sizeof mot - 1) mot[n++] = c;
        }
        mot[n] = 0; v[k++] = strdup(mot);
        if (k - base >= max || k >= 1023) {
            v[k] = 0;
            if (!fork()) { execvp(v[0], v); echec(v[0]); _exit(127); }
            int st; wait(&st); if (st) rendu = 123;
            k = base; fait = 1;
        }
    }
    if (k > base || !fait) {
        v[k] = 0;
        if (!fork()) { execvp(v[0], v); echec(v[0]); _exit(127); }
        int st; wait(&st); if (st) rendu = 123;
    }
    return rendu;
}
