/* ---------- fuser : les identifiants sur la sortie standard, le reste sur la sortie d'erreur ---------- */
static int fait_fuser(int ac, char **av)
{
    static const char *u = "fuser [-cfu] fichier...";
    int i = 1, tout = 0, qui = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'c') tout = 1; else if (*o == 'f') tout = 0; else if (*o == 'u') qui = 1; else return usage(u);
        }
    }
    if (i >= ac) return usage(u);
    static struct fichinfo v[2048];
    for (; i < ac; i++) {
        struct stat s;
        if (stat(av[i], &s)) { echec(av[i]); continue; }
        long n = syscall(SYS_fichiers, (long)v, 2048, 0);
        if (n < 0) { echec("fuser"); break; }
        if (n > 2048) n = 2048;
        dprintf(2, "%s:", av[i]);
        for (long k = 0; k < n; k++) {
            if (v[k].pid == getpid() || v[k].dev != s.st_dev || (!tout && v[k].ino != s.st_ino)) continue;
            int deja = 0, repertoire = v[k].genre == 'c', projete = v[k].genre == 'm';
            for (long j = 0; j < n; j++) {
                if (v[j].pid != v[k].pid || v[j].dev != s.st_dev || (!tout && v[j].ino != s.st_ino)) continue;
                if (j < k) deja = 1;
                repertoire |= v[j].genre == 'c'; projete |= v[j].genre == 'm';
            }
            if (deja) continue;
            dprintf(1, " %d", v[k].pid);
            if (repertoire) dprintf(2, "c");
            if (projete) dprintf(2, "m");
            if (qui) { struct passwd *p = getpwuid(v[k].uid); dprintf(2, "(%s)", p ? p->pw_name : "?"); }
        }
        dprintf(2, "\n");
    }
    return erreur;
}
