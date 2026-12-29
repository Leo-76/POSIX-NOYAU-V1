/* at, batch, crontab (set-uid root) et le demon cron qui execute leurs travaux.
   Files : /var/spool/cron/<utilisateur> et /var/spool/at/<echeance>.<file>.<numero>, lisibles par root seul :
   un utilisateur ne les modifie que par ces commandes. Il n'y a pas de courrier : la sortie des travaux
   est ajoutee a /var/mail/<utilisateur>. at.allow ou at.deny (at, batch) et cron.allow ou cron.deny (crontab) disent qui peut s'en servir. */
#include <libc.h>

#define CRONTABS "/var/spool/cron"
#define TRAVAUX "/var/spool/at"
static const char *nom;
static int usage(const char *t) { dprintf(2, "usage: %s\n", t); return 2; }
static int echec(const char *s) { dprintf(2, "%s: %s : %s\n", nom, s, strerror(errno)); return 1; }
/* lire un fichier designe par l'utilisateur ne doit se faire qu'avec ses droits */
static FILE *ouvre_reel(const char *chemin)
{
    uid_t eu = geteuid(); gid_t eg = getegid();
    setegid(getgid()); seteuid(getuid());
    FILE *f = fopen(chemin, "r");
    int e = errno;
    seteuid(eu); setegid(eg);
    errno = e;
    return f;
}
static struct passwd *moi_meme(void)
{
    struct passwd *p = getpwuid(getuid());
    if (!p) dprintf(2, "%s: utilisateur inconnu\n", nom);
    return p;
}

/* un nom par ligne. Si x.allow existe, seuls ses noms passent ; sinon tous sauf ceux de x.deny ; sans
   l'un ni l'autre, personne. root passe toujours. */
static int dans_liste(const char *chemin, const char *qui)
{
    FILE *f = fopen(chemin, "r");
    if (!f) return -1;
    char l[128];
    int vu = 0;
    while (fgets(l, sizeof l, f)) { l[strcspn(l, " \t\r\n")] = 0; vu |= !strcmp(l, qui); }
    fclose(f);
    return vu;
}
static int autorise(const char *quoi)
{
    if (!getuid()) return 1;
    struct passwd *p = moi_meme();
    if (!p) return 0;
    char chemin[64];
    snprintf(chemin, sizeof chemin, "/etc/%s.allow", quoi);
    int r = dans_liste(chemin, p->pw_name);
    if (r < 0) {
        snprintf(chemin, sizeof chemin, "/etc/%s.deny", quoi);
        r = !dans_liste(chemin, p->pw_name);           /* absent : -1, donc refuse */
    }
    if (!r) dprintf(2, "%s: %s n'est pas autorise (/etc/%s.allow, /etc/%s.deny)\n", nom, p->pw_name, quoi, quoi);
    return r;
}

/* ---------- syntaxe crontab ---------- */
struct ligne { u64 minutes, heures, jours, mois, semaine; int jours_libres, semaine_libre; const char *commande; };
static int champ(const char **s, int min, int max, u64 *masque)
{
    const char *p = *s;
    while (*p == ' ' || *p == '\t') p++;
    *masque = 0;
    if (*p == '*') { for (int i = min; i <= max; i++) *masque |= 1UL << i; p++; }
    else for (;;) {
        if (!isdigit(*p)) return 0;
        int a = 0; while (isdigit(*p) && a < 1000) a = a * 10 + *p++ - '0';
        int b = a;
        if (*p == '-') { p++; if (!isdigit(*p)) return 0; b = 0; while (isdigit(*p) && b < 1000) b = b * 10 + *p++ - '0'; }
        if (a < min || b > max || a > b) return 0;
        for (int i = a; i <= b; i++) *masque |= 1UL << i;
        if (*p != ',') break;
        p++;
    }
    if (*p != ' ' && *p != '\t') return 0;
    *s = p;
    return 1;
}
/* 1 : ligne de travail ; 0 : vide ou commentaire ; -1 : incorrecte */
static int analyse(const char *s, struct ligne *l)
{
    while (*s == ' ' || *s == '\t') s++;
    if (!*s || *s == '#') return 0;
    const char *d = s; while (*d == ' ' || *d == '\t') d++;
    if (!champ(&s, 0, 59, &l->minutes) || !champ(&s, 0, 23, &l->heures)) return -1;
    while (*s == ' ' || *s == '\t') s++;
    l->jours_libres = *s == '*';
    if (!champ(&s, 1, 31, &l->jours) || !champ(&s, 1, 12, &l->mois)) return -1;
    while (*s == ' ' || *s == '\t') s++;
    l->semaine_libre = *s == '*';
    if (!champ(&s, 0, 6, &l->semaine)) return -1;
    while (*s == ' ' || *s == '\t') s++;
    l->commande = s;
    return *s ? 1 : -1;
}

/* ---------- crontab ---------- */
static int installe(FILE *f, const char *chemin, uid_t u)
{
    char tmp[PATH_MAX], l[1024]; int n = 0, faux = 0;
    snprintf(tmp, sizeof tmp, "%s.neuf", chemin);
    FILE *s = fopen(tmp, "w");
    if (!s) return echec(tmp);
    while (fgets(l, sizeof l, f)) {
        fputs(l, s);
        size_t k = strlen(l); if (k && l[k - 1] == '\n') l[k - 1] = 0;
        struct ligne x; n++;
        if (analyse(l, &x) < 0) { dprintf(2, "crontab: ligne %d incorrecte\n", n); faux = 1; }
    }
    if (fclose(s) || faux || chmod(tmp, 0600) || chown(tmp, u, getgid()) || rename(tmp, chemin)) {
        if (!faux) echec(chemin);
        unlink(tmp);
        return 1;
    }
    return 0;
}
static int fait_crontab(int ac, char **av)
{
    static const char *u = "crontab [fichier] | crontab -e | -l | -r";
    struct passwd *p = moi_meme();
    if (!p) return 1;
    char chemin[PATH_MAX];
    snprintf(chemin, sizeof chemin, CRONTABS "/%s", p->pw_name);
    if (ac > 1 && !strcmp(av[1], "-l")) {
        FILE *f = fopen(chemin, "r");
        if (!f) { dprintf(2, "crontab: pas de table pour %s\n", p->pw_name); return 1; }
        int c; while ((c = fgetc(f)) != EOF) putchar(c);
        fclose(f);
        return 0;
    }
    if (ac > 1 && !strcmp(av[1], "-r")) return unlink(chemin) ? echec("-r") : 0;
    if (ac > 1 && !strcmp(av[1], "-e")) {
        char copie[] = "/tmp/crontabXXXXXX";
        uid_t eu = geteuid();
        seteuid(getuid());                     /* la copie et l'editeur avec les droits de l'utilisateur */
        int d = mkstemp(copie);
        seteuid(eu);
        if (d < 0) return echec(copie);
        FILE *f = fopen(chemin, "r");
        if (f) { char b[512]; size_t n; while ((n = fread(b, 1, sizeof b, f))) write(d, b, n); fclose(f); }
        close(d);
        pid_t fils = fork();
        if (!fils) {
            setgid(getgid()); setuid(getuid());
            const char *ed = getenv("EDITOR");
            execlp(ed && *ed ? ed : "vi", ed && *ed ? ed : "vi", copie, (char *)0);
            echec("editeur"); _exit(127);
        }
        int e = 1; while (fils > 0 && waitpid(fils, &e, 0) < 0 && errno == EINTR) {}
        int r = 1;
        if (!e && (f = ouvre_reel(copie))) { r = installe(f, chemin, p->pw_uid); fclose(f); }
        unlink(copie);
        return r;
    }
    if (ac > 2 || (ac == 2 && av[1][0] == '-' && av[1][1])) return usage(u);
    FILE *f = ac == 2 && strcmp(av[1], "-") ? ouvre_reel(av[1]) : stdin;
    if (!f) return echec(av[1]);
    return installe(f, chemin, p->pw_uid);
}

/* ---------- dates de at ---------- */
static const char *mois_[] = { "jan", "feb", "mar", "apr", "may", "jun", "jul", "aug", "sep", "oct", "nov", "dec" };
static const char *jours_[] = { "sun", "mon", "tue", "wed", "thu", "fri", "sat" };
static void blancs(const char **s) { while (**s == ' ' || **s == ',') (*s)++; }
static int mot(const char **s, const char *m)
{
    blancs(s);
    size_t n = strlen(m);
    if (strncmp(*s, m, n)) return 0;
    *s += n;
    return 1;
}
static int chiffres(const char **s, int *n)
{
    blancs(s);
    int k = 0; *n = 0;
    while (isdigit(**s) && k < 9) *n = *n * 10 + *(*s)++ - '0', k++;
    return k;
}
/* nom anglais, complet ou abrege a trois lettres */
static int nomme(const char **s, const char **noms, int nb)
{
    blancs(s);
    for (int i = 0; i < nb; i++) if (!strncmp(*s, noms[i], 3)) { while (isalpha(**s)) (*s)++; return i; }
    return -1;
}
/* heure [date] [increment] ; rend -1 si le texte n'est pas compris */
static time_t date_at(const char *s)
{
    time_t maintenant = time(0);
    /* "utc" apres l'heure : tout se compte alors en temps universel */
    const char *z = strstr(s, "utc");
    int utc = z != NULL;
    struct tm t = utc ? *gmtime(&maintenant) : *localtime(&maintenant);
    int instant = 0, n, k;
    if (mot(&s, "now")) instant = 1;
    else {
        if (mot(&s, "noon")) t.tm_hour = 12, t.tm_min = 0;
        else if (mot(&s, "midnight")) t.tm_hour = 0, t.tm_min = 0;
        else {
            if (!(k = chiffres(&s, &n)) || k > 4) return -1;
            if (k > 2) t.tm_hour = n / 100, t.tm_min = n % 100;
            else { t.tm_hour = n; t.tm_min = 0; if (mot(&s, ":")) { if (!chiffres(&s, &n)) return -1; t.tm_min = n; } }
            int pm = mot(&s, "pm"), am = !pm && mot(&s, "am");
            if (am || pm) { if (t.tm_hour < 1 || t.tm_hour > 12) return -1; t.tm_hour = t.tm_hour % 12 + (pm ? 12 : 0); }
        }
        if (t.tm_hour > 23 || t.tm_min > 59) return -1;
        t.tm_sec = 0;
    }
    mot(&s, "utc");
    int date = 0, m, j;
    if (mot(&s, "today")) date = 1;
    else if (mot(&s, "tomorrow")) t.tm_mday++, date = 1;
    else if ((m = nomme(&s, mois_, 12)) >= 0) {
        int a, jour;
        if (!chiffres(&s, &jour) || jour < 1 || jour > 31) return -1;
        int futur = m < t.tm_mon || (m == t.tm_mon && jour < t.tm_mday);
        t.tm_mon = m; t.tm_mday = jour;
        if (chiffres(&s, &a)) t.tm_year = a - 1900; else t.tm_year += futur;
        date = 2;
    } else if ((j = nomme(&s, jours_, 7)) >= 0) t.tm_mday += (j - t.tm_wday + 7) % 7, date = 1;
    t.tm_isdst = -1;
    time_t quand = (utc ? timegm(&t) : mktime(&t));
    if (!instant && !date && quand <= maintenant) t.tm_mday++, quand = (utc ? timegm(&t) : mktime(&t));
    int plus = mot(&s, "+"), suivant = !plus && mot(&s, "next");
    if (plus || suivant) {
        n = 1;
        if (plus && !chiffres(&s, &n)) return -1;
        t = utc ? *gmtime(&quand) : *localtime(&quand);
        if (mot(&s, "minute")) t.tm_min += n;
        else if (mot(&s, "hour")) t.tm_hour += n;
        else if (mot(&s, "day")) t.tm_mday += n;
        else if (mot(&s, "week")) t.tm_mday += 7 * n;
        else if (mot(&s, "month")) t.tm_mon += n;
        else if (mot(&s, "year")) t.tm_year += n;
        else return -1;
        mot(&s, "s");
        quand = (utc ? timegm(&t) : mktime(&t));
    }
    blancs(&s);
    return *s ? -1 : quand;
}
/* -t [[CC]AA]MMJJhhmm[.SS] */
static time_t date_t_(const char *s)
{
    time_t maintenant = time(0);
    struct tm t = *localtime(&maintenant);
    const char *point = strchr(s, '.');
    size_t n = point ? (size_t)(point - s) : strlen(s);
    if (n != 8 && n != 10 && n != 12) return -1;
    for (size_t i = 0; i < n; i++) if (!isdigit(s[i])) return -1;
#define DEUX(p) (((p)[0] - '0') * 10 + (p)[1] - '0')
    if (n == 12) t.tm_year = DEUX(s) * 100 + DEUX(s + 2) - 1900, s += 4;
    else if (n == 10) t.tm_year = DEUX(s) + (DEUX(s) < 69 ? 100 : 0), s += 2;
    t.tm_mon = DEUX(s) - 1; t.tm_mday = DEUX(s + 2); t.tm_hour = DEUX(s + 4); t.tm_min = DEUX(s + 6);
    t.tm_sec = 0;
    if (point) { if (!isdigit(point[1]) || !isdigit(point[2]) || point[3]) return -1; t.tm_sec = DEUX(point + 1); }
    if (t.tm_mon < 0 || t.tm_mon > 11 || t.tm_mday < 1 || t.tm_mday > 31 || t.tm_hour > 23 || t.tm_min > 59 || t.tm_sec > 60) return -1;
    t.tm_isdst = -1;
    return mktime(&t);
}

/* ---------- at et batch ---------- */
static void date_lisible(time_t q, char *d, size_t n) { strftime(d, n, "%a %b %e %T %Y", localtime(&q)); }
/* ecrit 'valeur' pour le shell, quelle que soit sa forme */
static void cite(FILE *f, const char *v)
{
    fputc('\'', f);
    for (; *v; v++) if (*v == '\'') fputs("'\\''", f); else fputc(*v, f);
    fputc('\'', f);
}
/* travaux de l'appelant (tous pour root) : liste, ou suppression de ceux nommes */
static int parcourt(int supprime, int ac, char **av, char file)
{
    DIR *d = opendir(TRAVAUX);
    if (!d) return echec(TRAVAUX);
    int r = 0, faits[64] = { 0 };
    for (struct dirent *e; (e = readdir(d));) {
        char chemin[PATH_MAX]; struct stat s;
        if (!isdigit(e->d_name[0])) continue;
        snprintf(chemin, sizeof chemin, TRAVAUX "/%s", e->d_name);
        if (stat(chemin, &s) || (getuid() && s.st_uid != getuid())) continue;
        const char *p = strchr(e->d_name, '.');
        if (!p || (file && p[1] != file)) continue;
        int voulu = ac == 0;
        for (int i = 0; i < ac && i < 64; i++) if (!strcmp(av[i], e->d_name)) voulu = faits[i] = 1;
        if (!voulu) continue;
        if (supprime) { if (unlink(chemin)) r = echec(e->d_name); }
        else { char q[40]; date_lisible(strtol(e->d_name, 0, 10), q, sizeof q); printf("%s\t%s\n", e->d_name, q); }
    }
    closedir(d);
    for (int i = 0; i < ac && i < 64; i++) if (!faits[i]) { dprintf(2, "%s: %s : travail introuvable\n", nom, av[i]); r = 1; }
    return r;
}
static int fait_at(int ac, char **av, int lot)
{
    static const char *u = "at [-m] [-f fichier] [-q file] -t date | heure [date] [+n unite] ; at -l [travail...] ; at -r travail...";
    const char *fichier = NULL, *instant = NULL; char file = 0; int i = 1, liste = 0, retire = 0;
    for (; i < ac && !lot && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        char o = av[i][1];
        if (o == 'l') liste = 1; else if (o == 'r') retire = 1; else if (o == 'm') continue;
        else if (o == 'f' || o == 'q' || o == 't') {
            const char *v = av[i][2] ? av[i] + 2 : ++i < ac ? av[i] : NULL;
            if (!v) return usage(u);
            if (o == 'f') fichier = v; else if (o == 't') instant = v; else if (isalpha(*v) && !v[1]) file = *v; else return usage(u);
        } else return usage(u);
    }
    if (liste) return parcourt(0, ac - i, av + i, file);
    if (retire) return i < ac ? parcourt(1, ac - i, av + i, file) : usage(u);
    struct passwd *p = moi_meme();
    if (!p) return 1;
    time_t quand;
    if (lot) { if (ac > 1) return usage("batch"); quand = time(0); file = 'b'; }
    else if (instant) { if (i < ac) return usage(u); quand = date_t_(instant); }
    else {
        char t[256] = ""; size_t n = 0;
        for (; i < ac && n < sizeof t - 1; i++) n += snprintf(t + n, sizeof t - n, "%s ", av[i]);
        for (char *c = t; *c; c++) if (*c >= 'A' && *c <= 'Z') *c += 32;
        if (!*t) return usage(u);
        quand = date_at(t);
    }
    if (quand == (time_t)-1) { dprintf(2, "%s: date incomprise\n", nom); return 1; }
    FILE *e = fichier ? ouvre_reel(fichier) : stdin;
    if (!e) return echec(fichier);
    if (!file) file = 'a';
    /* ecrit sous un nom que cron ignore, puis publie d'un coup : jamais de travail a moitie ecrit */
    char provisoire[PATH_MAX], chemin[PATH_MAX];
    snprintf(provisoire, sizeof provisoire, TRAVAUX "/tmp.%d", (int)getpid());
    int d = open(provisoire, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    FILE *f = d < 0 ? NULL : fdopen(d, "w");
    if (!f) return echec(TRAVAUX);
    /* le travail retrouve le repertoire, le masque et l'environnement d'aujourd'hui */
    mode_t m = umask(0); umask(m);
    fprintf(f, "umask %o\n", m);
    for (char **v = environ; *v; v++) {
        const char *egal = strchr(*v, '=');
        if (!egal || !(isalpha(**v) || **v == '_')) continue;
        int bon = 1; for (const char *c = *v; c < egal; c++) if (!isalnum(*c) && *c != '_') bon = 0;
        if (!bon) continue;
        fprintf(f, "export %.*s=", (int)(egal - *v), *v); cite(f, egal + 1); fputc('\n', f);
    }
    char ici[PATH_MAX];
    if (getcwd(ici, sizeof ici)) { fputs("cd ", f); cite(f, ici); fputs(" || exit 1\n", f); }
    int c; while ((c = fgetc(e)) != EOF) fputc(c, f);
    if (fclose(f) || chown(provisoire, p->pw_uid, getgid())) { int r = echec(provisoire); unlink(provisoire); return r; }
    int publie = -1;
    for (int num = 1; num < 1000 && publie; num++) {
        snprintf(chemin, sizeof chemin, TRAVAUX "/%ld.%c.%d", (long)quand, file, num);
        publie = link(provisoire, chemin);
        if (publie && errno != EEXIST) break;
    }
    if (publie) { int r = echec(TRAVAUX); unlink(provisoire); return r; }
    unlink(provisoire);
    char q[40]; date_lisible(quand, q, sizeof q);
    dprintf(2, "job %s at %s\n", chemin + sizeof TRAVAUX, q);
    return 0;
}

/* ---------- cron ---------- */
/* lance sh pour l'utilisateur ; entree : descripteur pret a servir d'entree standard */
static void lance(const struct passwd *p, const char *commande, int entree)
{
    char boite[PATH_MAX];
    snprintf(boite, sizeof boite, "/var/mail/%s", p->pw_name);
    pid_t f = fork();
    if (f) return;
    setsid();
    dup2(entree, 0); if (entree) close(entree);
    int s = open(boite, O_WRONLY | O_APPEND | O_CREAT, 0600);
    if (s < 0) s = open("/dev/null", O_WRONLY); else chown(boite, p->pw_uid, p->pw_gid);
    dup2(s, 1); dup2(s, 2); if (s > 2) close(s);
    gid_t g[NGROUPS_MAX]; int n = 0;
    struct group *gr; setgrent();
    while (n < NGROUPS_MAX && (gr = getgrent()))
        for (char **m = gr->gr_mem; *m; m++) if (!strcmp(*m, p->pw_name)) { g[n++] = gr->gr_gid; break; }
    endgrent();
    if (setlogin(p->pw_name) || setgroups(n, g) || setgid(p->pw_gid) || setuid(p->pw_uid)) _exit(126);
    setenv("HOME", p->pw_dir, 1); setenv("LOGNAME", p->pw_name, 1); setenv("SHELL", "/bin/sh", 1); setenv("PATH", "/bin", 1);
    if (chdir(p->pw_dir)) chdir("/");
    if (commande) execl("/bin/sh", "sh", "-c", commande, (char *)0);
    else execl("/bin/sh", "sh", (char *)0);
    _exit(127);
}
/* dans la commande, le premier % commence l'entree standard et les suivants sont des fins de ligne */
static void lance_ligne(const struct passwd *p, const char *s)
{
    char c[1024], e[1024]; size_t n = 0, ne = 0; int dans = 0;
    for (; *s && n < sizeof c - 1 && ne < sizeof e - 1; s++) {
        int lit = *s == '\\' && s[1] == '%';
        if (lit) s++;
        if (*s == '%' && !lit) { if (dans) e[ne++] = '\n'; dans = 1; continue; }
        if (dans) e[ne++] = *s; else c[n++] = *s;
    }
    c[n] = 0;
    if (dans) e[ne++] = '\n';
    int t[2];
    if (pipe(t)) return;
    write(t[1], e, ne); close(t[1]);        /* moins qu'un tampon de tube : ne bloque pas */
    lance(p, c, t[0]);
    close(t[0]);
}
/* rend le nombre de tables */
static int passe_crontabs(time_t maintenant)
{
    int tables = 0;
    struct tm t = *localtime(&maintenant);
    DIR *d = opendir(CRONTABS);
    if (!d) return 0;
    for (struct dirent *e; (e = readdir(d));) {
        struct passwd *p = e->d_name[0] == '.' ? NULL : getpwnam(e->d_name);
        if (!p) continue;
        tables++;
        char chemin[PATH_MAX], l[1024];
        snprintf(chemin, sizeof chemin, CRONTABS "/%s", e->d_name);
        FILE *f = fopen(chemin, "r");
        if (!f) continue;
        while (fgets(l, sizeof l, f)) {
            l[strcspn(l, "\n")] = 0;
            struct ligne x;
            if (analyse(l, &x) != 1 || !(x.minutes >> t.tm_min & 1) || !(x.heures >> t.tm_hour & 1) || !(x.mois >> (t.tm_mon + 1) & 1)) continue;
            int jm = x.jours >> t.tm_mday & 1, js = x.semaine >> t.tm_wday & 1;
            /* jour du mois et jour de semaine tous deux precises : l'un ou l'autre suffit */
            if (!x.jours_libres && !x.semaine_libre ? jm || js : jm && js) lance_ligne(p, x.commande);
        }
        fclose(f);
    }
    closedir(d);
    return tables;
}
/* lance les travaux echus et rend l'echeance du prochain */
static time_t passe_travaux(time_t maintenant)
{
    time_t prochain = LONG_MAX;
    DIR *d = opendir(TRAVAUX);
    if (!d) return prochain;
    for (struct dirent *e; (e = readdir(d));) {
        char chemin[PATH_MAX]; struct stat s;
        if (!isdigit(e->d_name[0])) continue;
        time_t quand = strtol(e->d_name, 0, 10);
        if (quand > maintenant) { if (quand < prochain) prochain = quand; continue; }
        snprintf(chemin, sizeof chemin, TRAVAUX "/%s", e->d_name);
        if (stat(chemin, &s)) continue;
        struct passwd *p = getpwuid(s.st_uid);
        int f = p ? open(chemin, O_RDONLY) : -1;
        unlink(chemin);
        if (f < 0) continue;
        lance(p, NULL, f);
        close(f);
    }
    closedir(d);
    return prochain;
}
/* le repertoire a-t-il change depuis la date donnee ? (stat n'ouvre rien et ne reserve rien) */
static int change(const char *chemin, time_t depuis)
{
    struct stat s;
    return !stat(chemin, &s) && s.st_mtime >= depuis;
}
static int demon(void)
{
    if (getuid()) { dprintf(2, "cron: reserve a root\n"); return 1; }
    signal(SIGINT, SIG_IGN); signal(SIGQUIT, SIG_IGN); signal(SIGHUP, SIG_IGN);
    chdir("/");
    time_t vu = time(0), prochain = passe_travaux(vu), tables_vues = vu;
    int tables = 1;                     /* a verifier a la premiere minute */
    long minute = vu / 60;
    /* au repos, cron ne fait que stat : aucun fichier ouvert, aucune memoire demandee */
    for (;;) {
        sleep(1);
        time_t t = time(0);
        if (t >= prochain || change(TRAVAUX, vu)) vu = t, prochain = passe_travaux(t);
        if (t / 60 != minute) {
            minute = t / 60;
            if (tables || change(CRONTABS, tables_vues)) tables_vues = t, tables = passe_crontabs(t);
        }
        int e; while (waitpid(-1, &e, WNOHANG) > 0) {}
    }
}
int main(int ac, char **av)
{
    const char *c = strrchr(av[0], '/'); nom = c ? c + 1 : av[0];
    if (!strcmp(nom, "crontab")) return autorise("cron") ? fait_crontab(ac, av) : 1;
    if ((!strcmp(nom, "at") || !strcmp(nom, "batch")) && !autorise("at")) return 1;
    if (!strcmp(nom, "at")) return fait_at(ac, av, 0);
    if (!strcmp(nom, "batch")) return fait_at(ac, av, 1);
    if (!strcmp(nom, "cron")) return demon();
    return usage("at | batch | crontab | cron");
}
