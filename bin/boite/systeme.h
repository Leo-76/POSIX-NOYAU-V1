/* df, nice, renice, fuser */
#include <sys/statvfs.h>
#include <sys/resource.h>

/* ---------- df : deux systemes de fichiers au plus, la memoire (/) et le disque (/disque) ---------- */
static int fait_df(int ac, char **av)
{
    int i = 1, ko = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'k') ko = 1; else if (*o != 'P' && *o != 't') return usage("df [-kPt] [fichier...]");
        }
    }
    static const struct { const char *nom, *monte; } fs[2] = { { "memoire", "/" }, { "disque", "/disque" } };
    int voulu[2] = { i >= ac, i >= ac };
    for (; i < ac; i++) {
        struct stat s;
        if (stat(av[i], &s)) echec(av[i]); else voulu[s.st_dev == 2] = 1;
    }
    printf("Filesystem %s Used Available Capacity Mounted on\n", ko ? "1024-blocks" : "512-blocks");
    for (int k = 0; k < 2; k++) {
        struct stat s; struct statvfs v;
        if (!voulu[k] || stat(fs[k].monte, &s) || (k && s.st_dev != 2) || statvfs(fs[k].monte, &v)) continue;
        u64 parbloc = v.f_frsize / (ko ? 1024 : 512), total = v.f_blocks * parbloc, libre = v.f_bavail * parbloc;
        u64 pris = (v.f_blocks - v.f_bfree) * parbloc;
        printf("%s %lu %lu %lu %lu%% %s\n", fs[k].nom, total, pris, libre, pris + libre ? (pris * 100 + pris + libre - 1) / (pris + libre) : 0, fs[k].monte);
    }
    return erreur;
}

/* ---------- nice, renice ---------- */
static int nombre_entier(const char *s, long *v) { char *f; *v = strtol(s, &f, 10); return *s && !*f; }
static int fait_nice(int ac, char **av)
{
    static const char *u = "nice [-n increment] commande [argument...]";
    int i = 1; long n = 10;
    if (i < ac && !strncmp(av[i], "-n", 2)) {
        char *v = valeur(av[i] + 1, &i, ac, av); i++;
        if (!v || !nombre_entier(v, &n)) return usage(u);
    }
    if (i < ac && !strcmp(av[i], "--")) i++;
    if (i >= ac) {                      /* sans commande : la valeur courante */
        if (ac > 1) return usage(u);
        printf("%d\n", getpriority(PRIO_PROCESS, 0));
        return 0;
    }
    errno = 0;
    if (nice((int)n) == -1 && errno) perror("nice");       /* la commande est lancee quand meme */
    execvp(av[i], av + i);
    int e = errno; echec(av[i]);
    return e == ENOENT ? 127 : 126;
}
static int fait_renice(int ac, char **av)
{
    static const char *u = "renice [-g|-p|-u] -n increment identifiant...";
    int i = 1, genre = PRIO_PROCESS, vu = 0; long n = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (!strcmp(av[i], "-g")) genre = PRIO_PGRP;
        else if (!strcmp(av[i], "-p")) genre = PRIO_PROCESS;
        else if (!strcmp(av[i], "-u")) genre = PRIO_USER;
        else if (av[i][1] == 'n') {
            char *v = valeur(av[i] + 1, &i, ac, av);
            if (!v || !nombre_entier(v, &n)) return usage(u);
            vu = 1;
        } else return usage(u);
    }
    if (!vu || i >= ac) return usage(u);
    for (; i < ac; i++) {
        long id;
        struct passwd *p = genre == PRIO_USER ? getpwnam(av[i]) : NULL;
        if (p) id = p->pw_uid;
        else if (!nombre_entier(av[i], &id)) { dprintf(2, "renice: identifiant incorrect : %s\n", av[i]); erreur = 1; continue; }
        errno = 0;
        int v = getpriority(genre, id);
        if (errno || setpriority(genre, id, v + (int)n)) echec(av[i]);
    }
    return erreur;
}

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

/* ---------- id [-G|-g|-u] [-nr] [utilisateur] ---------- */
static void id_nomme(int groupe, unsigned long n)
{
    if (groupe) { struct group *g = getgrgid(n); if (g) { printf("%s", g->gr_name); return; } }
    else { struct passwd *p = getpwuid(n); if (p) { printf("%s", p->pw_name); return; } }
    printf("%lu", n);
}
static void id_champ(const char *titre, int groupe, unsigned long n)
{
    struct group *g = groupe ? getgrgid(n) : NULL; struct passwd *p = groupe ? NULL : getpwuid(n);
    printf("%s=%lu", titre, n);
    if (g || p) printf("(%s)", g ? g->gr_name : p->pw_name);
}
static int fait_id(int ac, char **av)
{
    static const char *u = "id [utilisateur] | id -G|-g|-u [-nr] [utilisateur]";
    int i = 1, choix = 0, noms = 0, reel = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'G' || *o == 'g' || *o == 'u') { if (choix && choix != *o) return usage(u); choix = *o; }
            else if (*o == 'n') noms = 1; else if (*o == 'r') reel = 1; else return usage(u);
        }
    }
    if (ac - i > 1 || ((noms || reel) && !choix)) return usage(u);
    uid_t ru = getuid(), eu = geteuid(); gid_t rg = getgid(), eg = getegid();
    static gid_t g[NGROUPS_MAX + 2]; int n = 0;
    if (i < ac) {
        struct passwd *p = getpwnam(av[i]);
        if (!p) { dprintf(2, "id: utilisateur inconnu : %s\n", av[i]); return 1; }
        ru = eu = p->pw_uid; rg = eg = p->pw_gid;
        char nom[64]; snprintf(nom, sizeof nom, "%s", p->pw_name);
        struct group *gr; setgrent();
        while (n < NGROUPS_MAX && (gr = getgrent()))
            for (char **m = gr->gr_mem; *m; m++) if (!strcmp(*m, nom)) { g[n++] = gr->gr_gid; break; }
        endgrent();
    } else { n = getgroups(NGROUPS_MAX, g); if (n < 0) n = 0; }
    if (choix == 'u') { if (noms) id_nomme(0, reel ? ru : eu); else printf("%u", reel ? ru : eu); }
    else if (choix == 'g') { if (noms) id_nomme(1, reel ? rg : eg); else printf("%u", reel ? rg : eg); }
    else if (choix == 'G') {
        if (noms) id_nomme(1, rg); else printf("%u", rg);
        if (eg != rg) { printf(" "); if (noms) id_nomme(1, eg); else printf("%u", eg); }
        for (int k = 0; k < n; k++) if (g[k] != rg && g[k] != eg) { printf(" "); if (noms) id_nomme(1, g[k]); else printf("%u", g[k]); }
    } else {
        id_champ("uid", 0, ru); id_champ(" gid", 1, rg);
        if (eu != ru) id_champ(" euid", 0, eu);
        if (eg != rg) id_champ(" egid", 1, eg);
        for (int k = 0; k < n; k++) id_champ(k ? "," : " groups", 1, g[k]);
    }
    printf("\n");
    return 0;
}
