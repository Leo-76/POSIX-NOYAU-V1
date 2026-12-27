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
