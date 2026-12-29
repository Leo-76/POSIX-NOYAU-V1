#include "../diff.h"
/* ps [-aAdefl] [-g sessions] [-G groupes] [-p processus] [-u utilisateurs] [-U utilisateurs] [-o format]...
   Le noyau ne donne pas les arguments : args vaut le nom du programme. -t choisit par terminal
   (console, pts/N, ?) ; -n nom est accepte mais le fichier n'est pas lu : les donnees viennent du noyau. */
enum { PS_PID, PS_PPID, PS_PGID, PS_USER, PS_RUSER, PS_GROUP, PS_RGROUP, PS_UID, PS_NICE, PS_ETIME, PS_TIME, PS_PCPU, PS_COMM, PS_ARGS, PS_S, PS_TTY, PS_VSZ, PS_NB };
static const struct { const char *nom, *titre; int largeur; } ps_champs[PS_NB] = {
    { "pid", "PID", 5 }, { "ppid", "PPID", 5 }, { "pgid", "PGID", 5 }, { "user", "USER", -8 }, { "ruser", "RUSER", -8 },
    { "group", "GROUP", -8 }, { "rgroup", "RGROUP", -8 }, { "uid", "UID", 5 }, { "nice", "NI", 3 }, { "etime", "ELAPSED", 11 },
    { "time", "TIME", 8 }, { "pcpu", "%CPU", 5 }, { "comm", "COMMAND", -15 }, { "args", "COMMAND", -15 }, { "s", "S", 1 },
    { "tty", "TT", -7 }, { "vsz", "VSZ", 7 } };
static struct { int champ; const char *titre; } ps_cols[32];
static int ps_ncols;
/* interne : un titre finit a la virgule ; sinon il prend le reste de l'argument */
static int ps_format(char *f, int interne)
{
    while (*f) {
        while (*f == ' ' || *f == ',') f++;
        if (!*f) break;
        char *nom = f;
        while (*f && *f != ' ' && *f != ',' && *f != '=') f++;
        size_t l = f - nom;
        const char *titre = NULL;
        if (*f == '=') {
            titre = f + 1;
            f += interne ? strcspn(f, ",") : strlen(f);
            if (*f) *f++ = 0;
        }
        else if (*f) f++;
        int k = 0;
        while (k < PS_NB && (strlen(ps_champs[k].nom) != l || strncmp(nom, ps_champs[k].nom, l))) k++;
        if (k == PS_NB || ps_ncols == 32) { dprintf(2, "ps: colonne inconnue : %.*s\n", (int)l, nom); return -1; }
        ps_cols[ps_ncols].champ = k; ps_cols[ps_ncols++].titre = titre ? titre : ps_champs[k].titre;
    }
    return 0;
}
/* valeur dans une liste separee par des virgules ou des blancs ; genre : 0 nombre, 1 utilisateur, 2 groupe */
static int ps_dans(const char *liste, long v, int genre)
{
    while (*liste) {
        char mot[64]; size_t n = strcspn(liste, ", ");
        if (n && n < sizeof mot) {
            memcpy(mot, liste, n); mot[n] = 0;
            struct passwd *u = genre == 1 ? getpwnam(mot) : NULL;
            struct group *g = genre == 2 ? getgrnam(mot) : NULL;
            char *f; long x = strtol(mot, &f, 10);
            if (u ? (long)u->pw_uid == v : g ? (long)g->gr_gid == v : !*f && x == v) return 1;
        }
        liste += n;
        if (*liste) liste++;
    }
    return 0;
}
static void ps_terminal(char *t, size_t n, int tty)
{
    if (tty < 0) snprintf(t, n, "?"); else if (!tty) snprintf(t, n, "console"); else snprintf(t, n, "pts/%d", tty - 1);
}
/* -t : liste de terminaux ; "tty" et "/dev/..." sont admis */
static int ps_sur(const char *liste, int tty)
{
    char nom[16];
    ps_terminal(nom, sizeof nom, tty);
    while (*liste) {
        size_t n = strcspn(liste, ", ");
        const char *m = liste;
        if (n > 5 && !strncmp(m, "/dev/", 5)) m += 5, n -= 5, liste += 5;
        if ((n == strlen(nom) && !strncmp(m, nom, n)) || (!tty && n == 3 && !strncmp(m, "tty", 3))) return 1;
        liste += n;
        if (*liste) liste++;
    }
    return 0;
}
static void ps_duree(char *t, size_t n, long s, int court)
{
    if (s >= 86400) snprintf(t, n, "%ld-%02ld:%02ld:%02ld", s / 86400, s / 3600 % 24, s / 60 % 60, s % 60);
    else if (s >= 3600 || !court) snprintf(t, n, "%02ld:%02ld:%02ld", s / 3600, s / 60 % 60, s % 60);
    else snprintf(t, n, "%02ld:%02ld", s / 60, s % 60);
}
static void ps_valeur(char *t, size_t n, const struct procinfo *p, int champ, long hz)
{
    switch (champ) {
    case PS_PID: snprintf(t, n, "%d", p->pid); break;
    case PS_PPID: snprintf(t, n, "%d", p->ppid); break;
    case PS_PGID: snprintf(t, n, "%d", p->pgid); break;
    case PS_USER: case PS_RUSER: {
        unsigned id = champ == PS_USER ? p->euid : p->uid;
        struct passwd *u = getpwuid(id);
        if (u) snprintf(t, n, "%s", u->pw_name); else snprintf(t, n, "%u", id);
        break;
    }
    case PS_GROUP: case PS_RGROUP: {                /* le noyau ne rapporte que le groupe reel */
        struct group *g = getgrgid(p->gid);
        if (g) snprintf(t, n, "%s", g->gr_name); else snprintf(t, n, "%u", p->gid);
        break;
    }
    case PS_UID: snprintf(t, n, "%u", p->uid); break;
    case PS_NICE: snprintf(t, n, "%d", p->nice); break;
    case PS_ETIME: ps_duree(t, n, p->age / hz, 1); break;
    case PS_TIME: ps_duree(t, n, p->temps / hz, 0); break;
    case PS_PCPU: { unsigned long m = p->age ? p->temps * 1000 / p->age : 0; snprintf(t, n, "%lu.%lu", m / 10, m % 10); break; }
    case PS_TTY: ps_terminal(t, n, p->tty); break;
    case PS_VSZ: snprintf(t, n, "%lu", p->vsz); break;
    case PS_S: snprintf(t, n, "%s", p->zombie ? "Z" : "-"); break;
    default: snprintf(t, n, "%s%s", p->nom, p->zombie ? " <defunct>" : "");
    }
}
static int fait_ps(int ac, char **av)
{
    static const char *u = "ps [-aAdefl] [-g|-G|-p|-t|-u|-U liste] [-n nom] [-o format]...";
    int tous = 0, sans_chefs = 0, complet = 0, longue = 0;
    const char *sess = NULL, *grp = NULL, *pids = NULL, *eff = NULL, *reels = NULL, *termi = NULL;
    for (int i = 1; i < ac; i++) for (char *p = av[i] + (av[i][0] == '-'); *p; p++) {
        if (*p == 'e' || *p == 'A' || *p == 'a') tous = 1; else if (*p == 'd') tous = sans_chefs = 1;
        else if (*p == 'f') complet = 1; else if (*p == 'l') longue = 1;
        else if (strchr("gGnoptuU", *p)) {
            char o = *p, *v = valeur(p, &i, ac, av);
            if (!v) return usage(u);
            if (o == 'o') { if (ps_format(v, 0)) return 2; }
            else if (o == 't') termi = v; else if (o == 'n') { if (access(v, R_OK)) { echec(v); return 2; } }
            else if (o == 'g') sess = v; else if (o == 'G') grp = v; else if (o == 'p') pids = v; else if (o == 'u') eff = v; else reels = v;
            break;
        } else return usage(u);
    }
    static struct procinfo v[128];
    long n = syscall(SYS_procliste, (long)v, 128, 0), hz = sysconf(_SC_CLK_TCK);
    if (n < 0) { echec("ps"); return 1; }
    if (hz <= 0) hz = 100;
    if (!ps_ncols) {
        static char normal[] = "pid,tty=TTY,time,comm=CMD", plein[] = "user=UID,pid,ppid,tty=TTY,time,comm=CMD",
                    detail[] = "s,uid,pid,ppid,nice,vsz=SZ,tty=TTY,time,comm=CMD", les_deux[] = "s,user=UID,pid,ppid,nice,vsz=SZ,etime,tty=TTY,time,comm=CMD";
        ps_format(complet && longue ? les_deux : complet ? plein : longue ? detail : normal, 1);
    }
    int sid = 0, choix = sess || grp || pids || eff || reels || termi;
    for (long i = 0; i < n; i++) if (v[i].pid == getpid()) sid = v[i].sid;
    int titres = 0;
    for (int k = 0; k < ps_ncols; k++) titres |= *ps_cols[k].titre != 0;
    for (long i = titres ? -1 : 0; i < n; i++) {
        if (i >= 0) {
            const struct procinfo *p = &v[i];
            int pris = tous ? !(sans_chefs && p->pid == p->sid) : !choix && p->sid == sid;
            if ((sess && ps_dans(sess, p->sid, 0)) || (grp && ps_dans(grp, p->gid, 2)) || (pids && ps_dans(pids, p->pid, 0))
                || (eff && ps_dans(eff, p->euid, 1)) || (reels && ps_dans(reels, p->uid, 1)) || (termi && ps_sur(termi, p->tty))) pris = 1;
            if (!pris) continue;
        }
        for (int k = 0; k < ps_ncols; k++) {
            char t[64];
            int champ = ps_cols[k].champ, l = ps_champs[champ].largeur;
            if (i < 0) snprintf(t, sizeof t, "%s", ps_cols[k].titre); else ps_valeur(t, sizeof t, &v[i], champ, hz);
            if (k) putchar(' ');
            if (l < 0 && k == ps_ncols - 1) fputs(t, stdout); else printf("%*s", l, t);
        }
        putchar('\n');
    }
    return 0;
}
