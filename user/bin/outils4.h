/* file, pathchk, getconf, time, uuencode, uudecode, strings, tsort, expand, unexpand, asa, logger, locale, mesg, kill, pr */
#include <syslog.h>
#include <langinfo.h>
#include <sys/resource.h>

static int usage(const char *texte) { dprintf(2, "usage: %s\n", texte); return 2; }
/* valeur d'une option : collee a la lettre, sinon argument suivant */
static char *valeur(char *o, int *i, int ac, char **av) { return o[1] ? o + 1 : *i + 1 < ac ? av[++*i] : NULL; }

/* ---------- file ---------- */
static const char *nature(const unsigned char *b, ssize_t n)
{
    if (n >= 4 && !memcmp(b, "\177ELF", 4)) return "ELF 64-bit executable";
    if (n >= 262 && !memcmp(b + 257, "ustar", 5)) return "tar archive";
    if (n >= 6 && !memcmp(b, "070707", 6)) return "cpio archive";
    for (ssize_t i = 0; i < n; i++)
        if (!b[i] || (b[i] < 32 && !strchr("\t\n\v\f\r\b\033", b[i]))) return "data";
    for (ssize_t i = 0; i < n; i++) if (b[i] >= 128) return "text, non-ASCII";
    if (n > 2 && b[0] == '#' && b[1] == '!') return "commands text";
    if (!strncmp((const char *)b, "#include", 8) || strstr((const char *)b, "\n#include")) return "c program text";
    return "ASCII text";
}
static int fait_file(int ac, char **av)
{
    int i = 1, simple = 0, lien = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'i') simple = 1;
            else if (*o == 'h') lien = 1;
            else return usage("file [-hi] fichier...");
        }
    }
    if (i >= ac) return usage("file [-hi] fichier...");
    for (; i < ac; i++) {
        struct stat s; const char *t;
        static unsigned char b[1025];
        if ((lien || stat(av[i], &s)) && lstat(av[i], &s)) { printf("%s: cannot open (%s)\n", av[i], strerror(errno)); continue; }
        if (S_ISLNK(s.st_mode)) {
            char but[PATH_MAX]; ssize_t k = readlink(av[i], but, sizeof but - 1);
            but[k < 0 ? 0 : k] = 0;
            printf("%s: symbolic link to %s\n", av[i], but); continue;
        }
        if (S_ISDIR(s.st_mode)) t = "directory";
        else if (S_ISFIFO(s.st_mode)) t = "fifo";
        else if (S_ISCHR(s.st_mode)) t = "character special";
        else if (simple) t = "regular file";
        else if (!s.st_size) t = "empty";
        else {
            int f = open(av[i], O_RDONLY);
            if (f < 0) { printf("%s: cannot open (%s)\n", av[i], strerror(errno)); continue; }
            ssize_t n = read(f, b, sizeof b - 1); close(f);
            if (n < 0) n = 0;
            b[n] = 0; t = nature(b, n);
        }
        printf("%s: %s\n", av[i], t);
    }
    return 0;
}

/* ---------- pathchk ---------- */
static int fait_pathchk(int ac, char **av)
{
    int i = 1, portable = 0, tirets = 0, r = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'p') portable = 1; else if (*o == 'P') tirets = 1;
            else return usage("pathchk [-pP] chemin...");
        }
    }
    if (i >= ac) return usage("pathchk [-pP] chemin...");
    for (; i < ac; i++) {
        const char *p = av[i], *pourquoi = NULL;
        size_t max_nom = portable ? 14 : NAME_MAX, max_chemin = portable ? 255 : PATH_MAX - 1;
        if (!*p && (tirets || portable)) pourquoi = "chemin vide";
        else if (strlen(p) > max_chemin) pourquoi = "chemin trop long";
        for (const char *c = p; *c && !pourquoi;) {
            if (*c == '/') { c++; continue; }
            const char *fin = c; while (*fin && *fin != '/') fin++;
            if ((size_t)(fin - c) > max_nom) pourquoi = "nom trop long";
            if (tirets && *c == '-') pourquoi = "nom commencant par -";
            for (const char *x = c; portable && x < fin; x++)
                if (!isalnum(*x) && !strchr("._-", *x)) pourquoi = "caractere non portable";
            c = fin;
        }
        if (!pourquoi && !portable && *p) {             /* un prefixe qui n'est pas un repertoire consultable */
            struct stat s;
            if (stat(p, &s) && errno != ENOENT) pourquoi = strerror(errno);
        }
        if (pourquoi) { dprintf(2, "pathchk: %s : %s\n", p, pourquoi); r = 1; }
    }
    return r;
}

/* ---------- getconf ---------- */
static int fait_getconf(int ac, char **av)
{
    static const struct { const char *n; int genre; long v; } t[] = {
        { "ARG_MAX", 0, _SC_ARG_MAX }, { "CHILD_MAX", 0, _SC_CHILD_MAX }, { "CLK_TCK", 0, _SC_CLK_TCK }, { "NGROUPS_MAX", 0, _SC_NGROUPS_MAX },
        { "OPEN_MAX", 0, _SC_OPEN_MAX }, { "STREAM_MAX", 0, _SC_STREAM_MAX }, { "TZNAME_MAX", 0, _SC_TZNAME_MAX },
        { "_POSIX_VERSION", 0, _SC_VERSION }, { "PAGESIZE", 0, _SC_PAGESIZE }, { "PAGE_SIZE", 0, _SC_PAGESIZE },
        { "LINK_MAX", 1, _PC_LINK_MAX }, { "MAX_CANON", 1, _PC_MAX_CANON }, { "MAX_INPUT", 1, _PC_MAX_INPUT },
        { "NAME_MAX", 1, _PC_NAME_MAX }, { "PATH_MAX", 1, _PC_PATH_MAX }, { "PIPE_BUF", 1, _PC_PIPE_BUF },
        { "CHAR_BIT", 2, CHAR_BIT }, { "INT_MAX", 2, INT_MAX }, { "INT_MIN", 2, INT_MIN }, { "UINT_MAX", 2, UINT_MAX },
        { "LONG_MAX", 2, LONG_MAX }, { "LONG_MIN", 2, LONG_MIN }, { "SSIZE_MAX", 2, SSIZE_MAX }, { "LINE_MAX", 2, 2048 },
        { "BC_BASE_MAX", 2, 99 }, { "BC_DIM_MAX", 2, 2048 }, { "BC_SCALE_MAX", 2, 99 }, { "BC_STRING_MAX", 2, 1000 } };
    int n = sizeof t / sizeof *t, i = 1;
    if (i < ac && !strcmp(av[i], "--")) i++;
    if (i < ac && !strcmp(av[i], "-a")) {
        for (int k = 0; k < n; k++) printf("%s %ld\n", t[k].n, t[k].genre == 0 ? sysconf(t[k].v) : t[k].genre == 1 ? pathconf("/", t[k].v) : t[k].v);
        return 0;
    }
    if (i >= ac) return usage("getconf -a | getconf variable [chemin]");
    if (!strcmp(av[i], "PATH")) { puts("/bin"); return 0; }
    for (int k = 0; k < n; k++) if (!strcmp(av[i], t[k].n)) {
        if ((t[k].genre == 1) != (i + 1 < ac)) return usage(t[k].genre == 1 ? "getconf variable chemin" : "getconf variable");
        errno = 0;
        long v = t[k].genre == 0 ? sysconf(t[k].v) : t[k].genre == 1 ? pathconf(av[i + 1], t[k].v) : t[k].v;
        if (v == -1 && errno) { echec(av[i + 1 < ac ? i + 1 : i]); return 1; }
        if (v == -1 && t[k].genre != 2) puts("undefined"); else printf("%ld\n", v);
        return 0;
    }
    dprintf(2, "getconf: variable inconnue : %s\n", av[i]);
    return 1;
}

/* ---------- time ---------- */
static int fait_time(int ac, char **av)
{
    int i = 1;
    if (i < ac && !strcmp(av[i], "-p")) i++;
    if (i < ac && !strcmp(av[i], "--")) i++;
    if (i >= ac) return usage("time [-p] commande [argument...]");
    struct tms t; clock_t debut = times(&t);
    pid_t p = fork();
    if (p < 0) { echec("fork"); return 126; }
    if (!p) { execvp(av[i], av + i); int e = errno; echec(av[i]); _exit(e == ENOENT ? 127 : 126); }
    int e; while (waitpid(p, &e, 0) < 0 && errno == EINTR) {}
    clock_t fin = times(&t), v[3] = { fin - debut, t.tms_cutime, t.tms_cstime };
    static const char *noms[] = { "real", "user", "sys" };
    for (int k = 0; k < 3; k++) dprintf(2, "%s %ld.%02ld\n", noms[k], v[k] / CLK_TCK, v[k] % CLK_TCK * 100 / CLK_TCK);
    return WIFSIGNALED(e) ? 128 + WTERMSIG(e) : WEXITSTATUS(e);
}

/* ---------- uuencode, uudecode ---------- */
static const char b64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
static int fait_uuencode(int ac, char **av)
{
    int i = 1, m = 0;
    if (i < ac && !strcmp(av[i], "-m")) m = 1, i++;
    if (i < ac && !strcmp(av[i], "--")) i++;
    if (ac - i < 1 || ac - i > 2) return usage("uuencode [-m] [fichier] nom");
    FILE *f = ouvre(ac - i == 2 ? av[i] : NULL);
    if (!f) return 1;
    struct stat s = { 0 }; fstat(fileno(f), &s);
    printf("begin%s %o %s\n", m ? "-base64" : "", (ac - i == 2 ? s.st_mode : 0644) & 0777, av[ac - 1]);
    unsigned char b[57]; size_t n, max = m ? 57 : 45;
    while ((n = fread(b, 1, max, f))) {
        memset(b + n, 0, sizeof b - n);
        if (!m) putchar(n ? (int)n + 32 : '`');
        for (size_t k = 0; k < n; k += 3) {
            unsigned v = b[k] << 16 | b[k + 1] << 8 | b[k + 2];
            for (int j = 0; j < 4; j++) {
                unsigned c = v >> (18 - 6 * j) & 63;
                if (m) putchar(k + j > n ? '=' : b64[c]); else putchar(c ? c + 32 : '`');
            }
        }
        putchar('\n');
    }
    puts(m ? "====" : "`\nend");
    ferme(f);
    return erreur;
}
static int fait_uudecode(int ac, char **av)
{
    int i = 1; const char *sortie = NULL;
    if (i < ac && !strncmp(av[i], "-o", 2)) { sortie = valeur(av[i] + 1, &i, ac, av); i++; if (!sortie) return usage("uudecode [-o sortie] [fichier]"); }
    FILE *f = ouvre(i < ac ? av[i] : NULL);
    if (!f) return 1;
    char *l = NULL; size_t cap = 0; int m = -1; unsigned mode = 0; char *nom = NULL;
    while (m < 0 && ligne_de(f, &l, &cap)) {
        if (!strncmp(l, "begin ", 6)) m = 0; else if (!strncmp(l, "begin-base64 ", 13)) m = 1; else continue;
        char *p = strchr(l, ' '), *q;
        mode = strtol(p + 1, &q, 8);
        if (*q == ' ') nom = strdup(q + 1); else m = -1;
    }
    if (m < 0) { dprintf(2, "uudecode: pas de ligne begin\n"); return 1; }
    if (!sortie) sortie = nom;
    int d = !strcmp(sortie, "/dev/stdout") || !strcmp(sortie, "-") ? 1 : open(sortie, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (d < 0) { echec(sortie); return 1; }
    int fini = 0;
    while (!fini && ligne_de(f, &l, &cap)) {
        unsigned char b[512]; size_t n = 0; unsigned v = 0; int bits = 0;
        if (m) {
            if (!strcmp(l, "====")) { fini = 1; break; }
            for (char *p = l; *p && *p != '=' && n < sizeof b; p++) {
                const char *c = strchr(b64, *p);
                if (!c) continue;
                v = v << 6 | (c - b64); bits += 6;
                if (bits >= 8) bits -= 8, b[n++] = v >> bits;
            }
        } else {
            if (!strcmp(l, "end")) { fini = 1; break; }
            size_t voulu = *l ? (*l - 32) & 63 : 0, lg = strlen(l);
            for (size_t k = 1; n < voulu; k++) {
                v = v << 6 | (k < lg ? (l[k] - 32) & 63 : 0); bits += 6;
                if (bits >= 8) bits -= 8, b[n++] = v >> bits;
            }
        }
        if (n && write(d, b, n) != (ssize_t)n) { echec(sortie); return 1; }
    }
    if (d != 1) { fchmod(d, mode & 0777); close(d); }
    ferme(f);
    if (!fini) { dprintf(2, "uudecode: fin manquante\n"); return 1; }
    return erreur;
}

/* ---------- strings ---------- */
static int fait_strings(int ac, char **av)
{
    int i = 1; long min = 4; char base = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'a') continue;
            char l = *o, *v = valeur(o, &i, ac, av);
            if (!v) return usage("strings [-a] [-t d|o|x] [-n nombre] [fichier...]");
            if (l == 'n') min = atol(v); else if (l == 't' && strchr("dox", *v)) base = *v;
            else return usage("strings [-a] [-t d|o|x] [-n nombre] [fichier...]");
            break;
        }
    }
    if (min < 1 || min > 4096) return usage("strings [-n 1..4096] [fichier...]");
    char *t = malloc(min);
    do {
        FILE *f = ouvre(i < ac ? av[i] : NULL);
        if (!f) continue;
        long pos = 0, n = 0; int c;
        for (;; pos++) {
            c = fgetc(f);
            if (c == '\t' || (c >= 32 && c < 127)) {
                if (n < min) t[n++] = c; else putchar(c);
                if (n == min) {
                    n++;
                    if (base) printf(base == 'd' ? "%ld " : base == 'o' ? "%lo " : "%lx ", pos - min + 1);
                    fwrite(t, 1, min, stdout);
                }
            } else {
                if (n > min) putchar('\n');
                n = 0;
                if (c == EOF) break;
            }
        }
        ferme(f);
    } while (++i < ac);
    return erreur;
}

/* ---------- tsort ---------- */
static int fait_tsort(int ac, char **av)
{
    int i = 1;
    if (i < ac && !strcmp(av[i], "--")) i++;
    if (ac - i > 1) return usage("tsort [fichier]");
    FILE *f = ouvre(i < ac ? av[i] : NULL);
    if (!f) return 1;
    char **mot = NULL; int n = 0, cap = 0, *arc = NULL, na = 0, capa = 0, paire = -1, r = 0;
    char w[1024]; int c, k = 0;
    do {
        c = fgetc(f);
        if (c != EOF && !isspace(c)) { if (k < (int)sizeof w - 1) w[k++] = c; continue; }
        if (!k) continue;
        w[k] = 0; k = 0;
        int x = 0; while (x < n && strcmp(mot[x], w)) x++;
        if (x == n) {
            if (n == cap) mot = realloc(mot, (cap = cap * 2 + 32) * sizeof *mot);
            mot[n++] = strdup(w);
        }
        if (paire < 0) { paire = x; continue; }
        if (paire != x) {
            if (na == capa) arc = realloc(arc, (capa = capa * 2 + 32) * 2 * sizeof *arc);
            arc[na * 2] = paire; arc[na * 2 + 1] = x; na++;
        }
        paire = -1;
    } while (c != EOF);
    ferme(f);
    if (paire >= 0) { dprintf(2, "tsort: nombre impair de mots\n"); return 1; }
    int *entrants = calloc(n + 1, sizeof *entrants); char *fait = calloc(n + 1, 1);
    for (int a = 0; a < na; a++) entrants[arc[a * 2 + 1]]++;
    for (int sortis = 0; sortis < n; sortis++) {
        int x = 0; while (x < n && (fait[x] || entrants[x])) x++;
        if (x == n) {                       /* boucle : on la coupe et on le signale */
            x = 0; while (fait[x]) x++;
            dprintf(2, "tsort: boucle passant par %s\n", mot[x]); r = 1;
        }
        fait[x] = 1; puts(mot[x]);
        for (int a = 0; a < na; a++) if (arc[a * 2] == x) entrants[arc[a * 2 + 1]]--;
    }
    return r ? r : erreur;
}

/* ---------- expand, unexpand ---------- */
struct taquets { long v[64]; int n; };
static int lit_taquets(struct taquets *t, const char *s)
{
    t->n = 0;
    while (*s) {
        char *f; long x = strtol(s, &f, 10);
        if (f == s || x < 1 || t->n == 64 || (t->n && x <= t->v[t->n - 1])) return 0;
        t->v[t->n++] = x;
        for (s = f; *s == ',' || *s == ' ';) s++;
    }
    return t->n > 0;
}
/* colonne du taquet suivant c, ou -1 s'il n'y en a plus */
static long taquet(const struct taquets *t, long c)
{
    if (t->n == 1) return (c / t->v[0] + 1) * t->v[0];
    for (int k = 0; k < t->n; k++) if (t->v[k] > c) return t->v[k];
    return -1;
}
static int fait_expand(int ac, char **av, int inverse)
{
    struct taquets t = { { 8 }, 1 }; int i = 1, tout = 0, liste = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (inverse && !strcmp(av[i], "-a")) { tout = 1; continue; }
        const char *v = av[i][1] == 't' ? valeur(av[i] + 1, &i, ac, av) : av[i] + 1;
        if (!v || !lit_taquets(&t, v)) return usage(inverse ? "unexpand [-a] [-t taquets] [fichier...]" : "expand [-t taquets] [fichier...]");
        liste = 1;
    }
    if (liste) tout = 1;
    do {
        FILE *f = ouvre(i < ac ? av[i] : NULL);
        if (!f) continue;
        long col = 0, blancs = 0, depart = 0; int c, tete = 1;
        while ((c = fgetc(f)) != EOF) {
            if (!inverse) {
                if (c == '\t') { long s = taquet(&t, col); if (s < 0) s = col + 1; for (; col < s; col++) putchar(' '); continue; }
            } else if ((c == ' ' || c == '\t') && (tete || tout)) {
                if (!blancs) depart = col;
                long s = taquet(&t, col);
                col = c == ' ' || s < 0 ? col + 1 : s;
                blancs++;
                continue;
            }
            if (blancs) {                   /* rend les blancs avec le plus de tabulations possible */
                long x = depart, s;
                while (blancs > 1 || c == '\n' || tete ? (s = taquet(&t, x)) >= 0 && s <= col : 0) putchar('\t'), x = s;
                for (; x < col; x++) putchar(' ');
                blancs = 0;
            }
            putchar(c);
            if (c == '\n') col = 0, tete = 1;
            else if (c == '\b') col = col ? col - 1 : 0;
            else col++, tete = 0;
        }
        for (long x = depart; blancs && x < col; x++) putchar(' ');
        ferme(f);
    } while (++i < ac);
    return erreur;
}

/* ---------- asa, logger, locale, mesg ---------- */
static int fait_asa(int ac, char **av)
{
    char *l = NULL; size_t cap = 0; int i = 1, deja = 0;
    do {
        FILE *f = ouvre(i < ac ? av[i] : NULL);
        while (f && ligne_de(f, &l, &cap)) {
            if (*l == '+') { if (deja) putchar('\r'); }
            else {
                if (deja) putchar('\n');
                if (*l == '0') putchar('\n'); else if (*l == '1') putchar('\f');
            }
            fputs(*l ? l + 1 : l, stdout); deja = 1;
        }
        ferme(f);
    } while (++i < ac);
    if (deja) putchar('\n');
    return erreur;
}
static int fait_logger(int ac, char **av)
{
    char m[400]; size_t n = 0; m[0] = 0;
    for (int i = 1; i < ac && n < sizeof m - 1; i++) n += snprintf(m + n, sizeof m - n, "%s%s", i > 1 ? " " : "", av[i]);
    struct passwd *p = getpwuid(getuid());
    openlog(p ? p->pw_name : "logger", 0, LOG_USER);
    syslog(LOG_NOTICE, "%s", m);
    return 0;
}
static int fait_locale(int ac, char **av)
{
    static const char *cat[] = { "LC_CTYPE", "LC_NUMERIC", "LC_TIME", "LC_COLLATE", "LC_MONETARY", "LC_MESSAGES" };
    if (ac == 1) {
        const char *tout = getenv("LC_ALL"), *lang = getenv("LANG");
        printf("LANG=%s\n", lang ? lang : "");
        for (int k = 0; k < 6; k++) printf("%s=\"C\"\n", cat[k]);
        printf("LC_ALL=%s\n", tout ? tout : "");
    } else if (!strcmp(av[1], "-a")) puts("C\nPOSIX");
    else if (!strcmp(av[1], "-m")) puts(nl_langinfo(CODESET));
    else for (int i = 1; i < ac; i++) {
        if (!strcmp(av[i], "charmap")) puts(nl_langinfo(CODESET));
        else { dprintf(2, "locale: nom non pris en charge : %s\n", av[i]); return 1; }
    }
    return 0;
}
static int fait_mesg(int ac, char **av)
{
    char *t = ttyname(0); struct stat s;
    if (!t || stat(t, &s)) { dprintf(2, "mesg: pas de terminal\n"); return 2; }
    if (ac == 1) { puts(s.st_mode & (S_IWGRP | S_IWOTH) ? "is y" : "is n"); return s.st_mode & (S_IWGRP | S_IWOTH) ? 0 : 1; }
    mode_t m;
    if (!strcmp(av[1], "y")) m = s.st_mode | S_IWGRP;
    else if (!strcmp(av[1], "n")) m = s.st_mode & ~(S_IWGRP | S_IWOTH);
    else return usage("mesg [y|n]");
    if (chmod(t, m & 07777)) { echec("mesg"); return 2; }
    return *av[1] == 'y' ? 0 : 1;
}

/* ---------- kill ---------- */
static const struct { const char *n; int s; } signaux[] = {
    { "HUP", SIGHUP }, { "INT", SIGINT }, { "QUIT", SIGQUIT }, { "ILL", SIGILL }, { "TRAP", SIGTRAP }, { "ABRT", SIGABRT }, { "BUS", SIGBUS },
    { "FPE", SIGFPE }, { "KILL", SIGKILL }, { "USR1", SIGUSR1 }, { "SEGV", SIGSEGV }, { "USR2", SIGUSR2 }, { "PIPE", SIGPIPE },
    { "ALRM", SIGALRM }, { "TERM", SIGTERM }, { "CHLD", SIGCHLD }, { "CONT", SIGCONT }, { "STOP", SIGSTOP }, { "TSTP", SIGTSTP },
    { "TTIN", SIGTTIN }, { "TTOU", SIGTTOU }, { "URG", SIGURG }, { "XCPU", SIGXCPU }, { "XFSZ", SIGXFSZ }, { "VTALRM", SIGVTALRM },
    { "PROF", SIGPROF }, { "SYS", SIGSYS } };
#define NB_SIGNAUX (int)(sizeof signaux / sizeof *signaux)
static int numero_signal(const char *n)
{
    if (isdigit(*n)) { char *f; long v = strtol(n, &f, 10); return !*f && v < NSIG ? (int)v : -1; }
    for (int k = 0; k < NB_SIGNAUX; k++) if (!strcmp(n, signaux[k].n)) return signaux[k].s;
    return -1;
}
static int fait_kill(int ac, char **av)
{
    static const char *u = "kill [-s signal | -signal] pid... | kill -l [numero]";
    int s = SIGTERM, i = 1;
    if (i < ac && !strcmp(av[i], "-l")) {
        if (i + 1 >= ac) { for (int k = 0; k < NB_SIGNAUX; k++) printf("%s%s", k ? " " : "", signaux[k].n); printf("\n"); return 0; }
        int v = atoi(av[i + 1]); if (v > 128) v -= 128;
        for (int k = 0; k < NB_SIGNAUX; k++) if (signaux[k].s == v) { puts(signaux[k].n); return 0; }
        dprintf(2, "kill: signal inconnu : %s\n", av[i + 1]); return 1;
    }
    if (i < ac && av[i][0] == '-' && av[i][1] && strcmp(av[i], "--")) {
        const char *n = av[i] + 1;
        if (!strcmp(n, "s")) { if (++i >= ac) return usage(u); n = av[i]; }
        if ((s = numero_signal(n)) < 0) { dprintf(2, "kill: signal inconnu : %s\n", n); return 2; }
        i++;
    }
    if (i < ac && !strcmp(av[i], "--")) i++;
    if (i >= ac) return usage(u);
    for (; i < ac; i++) {
        char *f; long p = strtol(av[i], &f, 10);
        if (!*av[i] || *f) { dprintf(2, "kill: identifiant incorrect : %s\n", av[i]); erreur = 1; }
        else if (kill(p, s)) echec(av[i]);
    }
    return erreur;
}

/* ---------- pr ---------- */
struct pr { int colonnes, travers, double_, sans_entete, fusion, largeur, longueur, marge, numero, chiffres, debut; char sepn, sep; const char *titre; };
static void pr_cellule(const struct pr *o, const char *s, long num, int larg, int derniere, long *col)
{
    long n = 0;
    if (o->numero && num) { printf("%*ld%c", o->chiffres, num, o->sepn); n = o->chiffres + (o->sepn == '\t' ? 8 - o->chiffres % 8 : 1); }
    for (; *s && (!larg || n < larg); s++, n++) putchar(*s);
    if (!derniere) { if (o->sep) putchar(o->sep); else for (; n <= larg; n++) putchar(' '); }
    *col += n;
}
static void pr_pages(const struct pr *o, struct lignes *t, int nf, const char *nom, time_t date)
{
    int entete = !o->sans_entete && o->longueur > 10;
    int corps = o->longueur - (entete ? 10 : 0); if (o->double_) corps = (corps + 1) / 2;
    int nc = o->fusion ? nf : o->colonnes;
    int total = 0; for (int k = 0; k < nf; k++) if (t[k].n > total) total = t[k].n;
    int larg = nc > 1 && !o->sep ? (o->largeur - (nc - 1)) / nc : 0;
    if (nc > 1 && o->sep) larg = 0;
    if (larg < 0) larg = 1;
    char d[32]; strftime(d, sizeof d, "%b %e %H:%M %Y", localtime(&date));
    for (int page = 1, pos = 0; pos < total; page++) {
        int reste = total - pos, lignes, parpage = o->fusion ? corps : corps * nc;
        if (reste > parpage) reste = parpage;
        lignes = o->fusion ? reste : (reste + nc - 1) / nc;
        int montre = page >= o->debut;
        if (montre && entete) printf("\n\n%*s%s %s Page %d\n\n\n", o->marge, "", d, o->titre ? o->titre : nom, page);
        for (int l = 0; montre && l < lignes; l++) {
            long col = 0;
            printf("%*s", o->marge, "");
            for (int c = 0; c < nc; c++) {
                const char *s = ""; long num = 0; int k;
                if (o->fusion) { k = pos + l; if (k < t[c].n) s = t[c].v[k]; if (!c) num = k + 1; }
                else {
                    k = o->travers ? l * nc + c : c * lignes + l;
                    if (k >= reste) break;
                    s = t[0].v[pos + k]; num = pos + k + 1;
                }
                int derniere = c == nc - 1 || (!o->fusion && (o->travers ? l * nc + c + 1 : (c + 1) * lignes + l) >= reste);
                pr_cellule(o, s, num, larg, derniere, &col);
                if (derniere) break;
            }
            putchar('\n');
            if (o->double_) putchar('\n');
        }
        if (montre && entete) {
            int ecrites = o->double_ ? lignes * 2 : lignes, pleine = o->longueur - 10;
            for (int l = ecrites; l < pleine + 5; l++) putchar('\n');
        }
        pos += reste;
    }
}
static int fait_pr(int ac, char **av)
{
    struct pr o = { .colonnes = 1, .largeur = 0, .longueur = 66, .chiffres = 5, .debut = 1, .sepn = '\t' };
    static const char *u = "pr [+page] [-colonnes] [-adFmt] [-h titre] [-l lignes] [-n[c][n]] [-o marge] [-s[c]] [-w largeur] [fichier...]";
    int i = 1;
    for (; i < ac && (av[i][0] == '-' || av[i][0] == '+') && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (av[i][0] == '+') { o.debut = atoi(av[i] + 1); continue; }
        if (isdigit(av[i][1])) { o.colonnes = atoi(av[i] + 1); continue; }
        for (char *c = av[i] + 1; *c; c++) {
            if (*c == 'a') o.travers = 1; else if (*c == 'd') o.double_ = 1; else if (*c == 't') o.sans_entete = 1;
            else if (*c == 'm') o.fusion = 1; else if (*c == 'F') continue;
            else if (*c == 's') { o.sep = c[1] ? c[1] : '\t'; break; }
            else if (*c == 'n') {
                o.numero = 1; c++;
                if (*c && !isdigit(*c)) o.sepn = *c++;
                if (isdigit(*c)) o.chiffres = atoi(c);
                break;
            } else if (strchr("hlow", *c)) {
                char l = *c, *v = valeur(c, &i, ac, av);
                if (!v) return usage(u);
                if (l == 'h') o.titre = v; else if (l == 'l') o.longueur = atoi(v); else if (l == 'o') o.marge = atoi(v); else o.largeur = atoi(v);
                break;
            } else return usage(u);
        }
    }
    if (o.colonnes < 1 || o.colonnes > 64 || o.longueur < 1) return usage(u);
    if (!o.largeur) o.largeur = o.sep ? 512 : 72;
    int nf = i < ac ? ac - i : 1;
    if (o.fusion) {
        struct lignes *t = calloc(nf, sizeof *t);
        for (int k = 0; k < nf; k++) { char *un[1] = { i + k < ac ? av[i + k] : "-" }; lit_tout(&t[k], 1, un, 0); }
        pr_pages(&o, t, nf, "", time(0));
    } else for (int k = 0; k < nf; k++) {
        struct lignes t = { 0 }; struct stat s;
        char *un[1] = { i + k < ac ? av[i + k] : "-" };
        lit_tout(&t, 1, un, 0);
        time_t d = i + k < ac && !stat(un[0], &s) ? s.st_mtime : time(0);
        pr_pages(&o, &t, 1, i + k < ac ? un[0] : "", d);
    }
    return erreur;
}
