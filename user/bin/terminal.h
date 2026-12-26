/* tput, tabs, tic, infocmp, untic */
#include <term.h>
#include "ti_noms.h"

static int tp_genre(const char *nom)
{
    for (unsigned i = 0; i < sizeof __ti_noms / sizeof *__ti_noms; i++) if (!strcmp(__ti_noms[i].court, nom)) return __ti_noms[i].genre;
    return 0;
}
static const char *tp_chaine(const char *nom) { char *s = tigetstr(nom); return s && s != (char *)-1 ? s : NULL; }
static void tp_envoie(const char *nom) { const char *s = tp_chaine(nom); if (s) putp(s); }
static void tp_taquets(int pas, int cols)
{
    if (!tp_chaine("tbc") || !tp_chaine("hts")) return;
    tp_envoie("cr"); tp_envoie("tbc");
    for (int c = 1; c + pas <= cols; c += pas) { for (int i = 0; i < pas; i++) putchar(' '); fflush(stdout); tp_envoie("hts"); }
    tp_envoie("cr");
}
/* les chaines d'initialisation (ou de remise a zero), puis les taquets */
static void tp_initialise(int remise)
{
    static const char *i[] = { "is1", "is2", "is3", "if", "iprog" }, *r[] = { "rs1", "rs2", "rs3", "rf" };
    int a_rs = tp_chaine("rs1") || tp_chaine("rs2") || tp_chaine("rs3") || tp_chaine("rf");
    const char **c = remise && a_rs ? r : i;
    for (int k = 0; k < (remise && a_rs ? 4 : 5); k++) {
        const char *s = tp_chaine(c[k]);
        if (!s) continue;
        if (!strcmp(c[k], "if") || !strcmp(c[k], "rf")) {            /* un nom de fichier a recopier */
            int f = open(s, O_RDONLY); char b[256]; ssize_t n;
            if (f >= 0) { fflush(stdout); while ((n = read(f, b, sizeof b)) > 0) write(1, b, n); close(f); }
        } else if (!strcmp(c[k], "iprog")) { pid_t p = fork(); if (!p) { execl(s, s, (char *)0); _exit(127); } if (p > 0) waitpid(p, NULL, 0); }
        else putp(s);
    }
    int it = tigetnum("it"), cols = tigetnum("cols");
    tp_taquets(it > 0 ? it : 8, cols > 0 ? cols : 80);
    struct termios t;
    if (!tcgetattr(2, &t)) {
        if (remise) { t.c_lflag |= ICANON | ECHO | ECHOE | ECHOK | ISIG; t.c_iflag |= ICRNL; }
        t.c_oflag |= OPOST; tcsetattr(2, TCSADRAIN, &t);
    }
}
/* une capacite et ses parametres ; rend le code de sortie, *pris le nombre de parametres lus */
static int tp_un(const char *nom, char **args, int reste, int *pris)
{
    *pris = 0;
    if (!strcmp(nom, "init")) { tp_initialise(0); return 0; }
    if (!strcmp(nom, "reset")) { tp_envoie("sgr0"); tp_envoie("cnorm"); tp_envoie("rmcup"); tp_initialise(1); return 0; }
    if (!strcmp(nom, "longname")) { const char *p = strrchr(cur_term->noms, '|'); puts(p ? p + 1 : cur_term->noms); return 0; }
    if (!strcmp(nom, "clear")) { const char *s = tp_chaine("clear"); if (!s) return 1; putp(s); return 0; }
    int genre = tp_genre(nom), n = tigetnum(nom), f = tigetflag(nom);
    const char *s = tp_chaine(nom);
    if (!genre) genre = n >= 0 ? 'n' : f == 1 ? 'b' : s ? 's' : 0;          /* capacite ajoutee par la description */
    if (!genre) { dprintf(2, "tput: %s: capacite inconnue\n", nom); return 4; }
    if (genre == 'b') return f == 1 ? 0 : 1;
    if (genre == 'n') { if (n < 0) return 255; printf("%d\n", n); return 0; }
    if (!s) return 1;
    long p[9] = { 0 };
    int veut = 0;                                       /* nombre de parametres demandes par la capacite */
    for (const char *q = s; (q = strstr(q, "%p")); q += 2) if (q[2] - '0' > veut) veut = q[2] - '0';
    for (int i = 0; i < veut && i < reste; i++) {
        char *fin; p[i] = strtol(args[i], &fin, 10);
        if (*fin || !*args[i]) p[i] = (long)args[i];
        (*pris)++;
    }
    putp(veut ? tparm(s, p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7], p[8]) : s);
    return 0;
}
static int fait_tput(int ac, char **av)
{
    const char *type = NULL;
    int i = 1, r = 0, err, lot = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (!strncmp(av[i], "-T", 2)) { type = av[i][2] ? av[i] + 2 : av[++i]; if (!type) goto usage; }
        else if (!strcmp(av[i], "-S")) lot = 1;
        else goto usage;
    }
    if (lot ? i != ac : i >= ac) goto usage;
    if (type) { unsetenv("LINES"); unsetenv("COLUMNS"); }        /* le type impose : la taille vient de lui */
    if (setupterm((char *)type, 1, &err) != OK) { dprintf(2, "tput: terminal inconnu\n"); return 3; }
    if (lot) {
        char ligne[512], *mot[12];
        int n;
        while (fgets(ligne, sizeof ligne, stdin)) {
            n = 0;
            for (char *m = strtok(ligne, " \t\n"); m && n < 11; m = strtok(NULL, " \t\n")) mot[n++] = m;
            if (!n) continue;
            if (n == 1 && !strcmp(mot[0], "!")) break;
            int pris, e = tp_un(mot[0], mot + 1, n - 1, &pris);
            if (e > r) r = e;
        }
    } else while (i < ac) {
        /* clear, init et reset se suivent ; une capacite a parametres prend les operandes suivants */
        int pris = 0, e = tp_un(av[i], av + i + 1, ac - i - 1, &pris);
        if (e > r) r = e;
        i += 1 + pris;
    }
    fflush(stdout);
    return r;
usage:
    dprintf(2, "usage: tput [-T type] operande...\n       tput -S\n");
    return 2;
}
static int fait_tabs(int ac, char **av)
{
    static const struct { const char *nom, *liste; } formats[] = {
        { "-a", "1,10,16,36,72" }, { "-a2", "1,10,16,40,72" }, { "-c", "1,8,12,16,20,55" }, { "-c2", "1,6,10,14,49" },
        { "-c3", "1,6,10,14,18,22,26,30,34,38,42,46,50,54,58,62,67" }, { "-f", "1,7,11,15,19,23" },
        { "-p", "1,5,9,13,17,21,25,29,33,37,41,45,49,53,57,61" }, { "-s", "1,10,55" }, { "-u", "1,12,20,44" },
    };
    const char *type = NULL, *liste = NULL;
    int pas = 8, err, i, pos[64], n = 0;
    for (i = 1; i < ac; i++) {
        const char *a = av[i];
        if (!strcmp(a, "--")) { i++; break; }
        if (!strncmp(a, "-T", 2)) { type = a[2] ? a + 2 : av[++i]; if (!type) goto usage; }
        else if (a[0] == '-' && isdigit(a[1]) && !a[2]) pas = a[1] - '0';
        else if (a[0] == '-') {
            unsigned k = 0;
            while (k < sizeof formats / sizeof *formats && strcmp(a, formats[k].nom)) k++;
            if (k == sizeof formats / sizeof *formats) goto usage;
            liste = formats[k].liste;
        } else break;
    }
    if (setupterm((char *)type, 1, &err) != OK) { dprintf(2, "tabs: terminal inconnu\n"); return 1; }
    int cols = tigetnum("cols") > 0 ? tigetnum("cols") : 80;
    if (!tp_chaine("tbc") || !tp_chaine("hts")) { dprintf(2, "tabs: ce terminal n'a pas de taquets reglables\n"); return 1; }
    /* liste explicite : des arguments separes par des virgules ou des blancs, "+n" relatif au precedent */
    char tout[256] = "";
    if (liste) snprintf(tout, sizeof tout, "%s", liste);
    for (; i < ac; i++) { size_t l = strlen(tout); snprintf(tout + l, sizeof tout - l, ",%s", av[i]); }
    for (char *p = tout; *p; ) {
        while (*p == ',' || *p == ' ') p++;
        if (!*p) break;
        int relatif = *p == '+', v;
        if (relatif) p++;
        if (!isdigit(*p) || (relatif && !n)) goto usage;
        v = strtol(p, &p, 10);
        if (relatif) v += pos[n - 1];
        if (v < 1 || (n && v <= pos[n - 1]) || n >= 64) goto usage;
        pos[n++] = v;
    }
    if (!n && pas > 0) for (int c = 1 + pas; c <= cols && n < 64; c += pas) pos[n++] = c;
    tp_envoie("cr"); tp_envoie("tbc");
    int col = 1;
    for (int k = 0; k < n && pos[k] <= cols; k++) {
        while (col < pos[k]) putchar(' '), col++;
        fflush(stdout); tp_envoie("hts");
    }
    tp_envoie("cr");
    printf("\n"); fflush(stdout);
    return 0;
usage:
    dprintf(2, "usage: tabs [-n|-a|-a2|-c|-c2|-c3|-f|-p|-s|-u] [-T type]\n       tabs [-T type] n[[,[+]n]...]\n");
    return 1;
}
static int fait_tic(int ac, char **av)
{
    const char *dossier = getenv("TERMINFO");
    int verifie = 0, i = 1, r = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (!strcmp(av[i], "-o") && i + 1 < ac) dossier = av[++i];
        else if (!strcmp(av[i], "-c")) verifie = 1;
        else goto usage;
    }
    if (i >= ac) goto usage;
    if (!dossier) { dossier = "/usr/share/terminfo"; if (!verifie) { mkdir("/usr", 0755); mkdir("/usr/share", 0755); } }
    for (; i < ac; i++) {
        int f = strcmp(av[i], "-") ? open(av[i], O_RDONLY) : 0;
        if (f < 0) { perror(av[i]); r = 1; continue; }
        static char texte[65536];
        size_t n = 0; ssize_t l;
        while (n < sizeof texte - 1 && (l = read(f, texte + n, sizeof texte - 1 - n)) > 0) n += l;
        texte[n] = 0;
        if (f) close(f);
        __ti_source = texte;                                   /* "use=" cherche d'abord dans ce fichier */
        for (const char *p = texte; *p; ) {
            const char *suite; int faute;
            TERMINAL *t = __ti_analyse(p, &suite, &faute);
            if (faute) { dprintf(2, "tic: %s: description incorrecte (ligne %d de l'entree)\n", av[i], faute); r = 1; break; }
            if (!t) break;
            if (!verifie && __ti_compile(t, dossier)) { perror(dossier); r = 1; }
            del_curterm(t);
            p = suite;
        }
        __ti_source = NULL;
    }
    return r;
usage:
    dprintf(2, "usage: tic [-c] [-o dossier] fichier...\n");
    return 2;
}

/* ---------- infocmp et untic ---------- */
struct ic_opt { int un, longs, largeur; char tri; };
static const char *ic_long(const char *court)
{
    for (unsigned i = 0; i < sizeof __ti_noms / sizeof *__ti_noms; i++) if (!strcmp(__ti_noms[i].court, court)) return __ti_noms[i].long_;
    return court;
}
static int ic_texte(char *d, int cap, const char *s)
{
    int n = 0;
    for (; *s && n < cap - 5; s++) {
        unsigned char c = *s;
        const char *e = c == 27 ? "\\E" : c == '\n' ? "\\n" : c == '\r' ? "\\r" : c == 128 ? "\\0" : c == 127 ? "^?" : c == ' ' ? "\\s" : NULL;
        if (e) n += snprintf(d + n, cap - n, "%s", e);
        else if (c < 32) n += snprintf(d + n, cap - n, "^%c", c + 64);
        else if (c == ',' || c == '\\' || c == '^') n += snprintf(d + n, cap - n, "\\%c", c);
        else if (c > 127) n += snprintf(d + n, cap - n, "\\%03o", c);
        else d[n++] = c;
    }
    d[n] = 0;
    return n;
}
static int ic_rang(int g) { return g == 'b' ? 0 : g == 'n' ? 1 : 2; }
static char ic_tri_courant = 'i';
static int ic_ordre(const void *a, const void *b)
{
    const struct capacite *x = a, *y = b;
    int d = ic_rang(x->type) - ic_rang(y->type);
    if (d) return d;
    return ic_tri_courant == 'l' ? strcmp(ic_long(x->nom), ic_long(y->nom)) : strcmp(x->nom, y->nom);
}
static struct capacite *ic_trouve(TERMINAL *t, const char *nom) { for (int i = 0; i < t->n; i++) if (!strcmp(t->c[i].nom, nom)) return &t->c[i]; return NULL; }
static void ic_champ(const char *texte, const struct ic_opt *o, int *col)
{
    int l = strlen(texte);
    if (o->un) { printf("\t%s\n", texte); return; }
    if (*col && *col + l + 1 > o->largeur) { printf("\n"); *col = 0; }
    if (!*col) { printf("\t%s", texte); *col = 8 + l; }
    else { printf(" %s", texte); *col += l + 1; }
}
static void ic_mot(char *d, int cap, const struct capacite *c, const struct ic_opt *o)
{
    const char *nom = o->longs ? ic_long(c->nom) : c->nom;
    int n = snprintf(d, cap, "%s", nom);
    if (c->type == 'n') n += snprintf(d + n, cap - n, "#%s", c->valeur);
    else if (c->type == 's') { n += snprintf(d + n, cap - n, "="); n += ic_texte(d + n, cap - n - 2, c->valeur); }
    else if (c->type == '@') n += snprintf(d + n, cap - n, "@");
    snprintf(d + n, cap - n, ",");
}
static void ic_decrit(TERMINAL *t, const struct ic_opt *o)
{
    char m[700];
    int col = 0;
    printf("%s,\n", t->noms);
    for (int i = 0; i < t->n; i++) { ic_mot(m, sizeof m, &t->c[i], o); ic_champ(m, o, &col); }
    if (col) printf("\n");
}
static TERMINAL *ic_charge(const char *nom, const char *dossier)
{
    const char *avant = getenv("TERMINFO");
    char *garde = avant ? strdup(avant) : NULL;
    if (dossier) setenv("TERMINFO", dossier, 1);
    TERMINAL *t = __ti_charge(nom);
    if (dossier) { if (garde) setenv("TERMINFO", garde, 1); else unsetenv("TERMINFO"); }
    free(garde);
    if (t) qsort(t->c, t->n, sizeof *t->c, ic_ordre);
    return t;
}
static int fait_infocmp(int ac, char **av)
{
    struct ic_opt o = { 0, 0, 60, 'i' };
    const char *a = NULL, *b = NULL;
    int i = 1, mode = 0;                          /* 'd', 'c', 'n', 'u' ou description */
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *p = av[i] + 1; *p; p++) {
            if (strchr("dcnu", *p)) mode = *p;
            else if (*p == '1') o.un = 1; else if (*p == 'I') o.longs = 0; else if (*p == 'L') o.longs = 1, o.tri = 'l';
            else if (strchr("ABsw", *p)) {
                char l = *p, *v = p[1] ? p + 1 : ++i < ac ? av[i] : NULL;
                if (!v) goto usage;
                if (l == 'A') a = v; else if (l == 'B') b = v; else if (l == 'w') o.largeur = atoi(v); else if (strchr("dil", *v)) o.tri = *v; else goto usage;
                break;
            } else goto usage;
        }
    }
    ic_tri_courant = o.tri;
    int n = ac - i;
    const char *defaut = getenv("TERM") && *getenv("TERM") ? getenv("TERM") : "noyau";
    if (!mode && n >= 2) mode = 'd';
    if (n > 16) goto usage;
    TERMINAL *t[16] = { 0 };
    int nt = n ? n : mode == 'n' ? 2 : 1;
    if ((mode == 'd' || mode == 'c' || mode == 'n') && nt == 1) goto usage;
    for (int k = 0; k < nt; k++) {
        const char *nom = n ? av[i + k] : defaut;
        if (!(t[k] = ic_charge(nom, k ? b : a))) { dprintf(2, "infocmp: %s: terminal inconnu\n", nom); return 1; }
        if (o.tri == 'd') { TERMINAL *x = __ti_charge(nom); if (x) t[k] = x; }          /* ordre de la base */
    }
    if (!mode) { ic_decrit(t[0], &o); return 0; }
    char m[700];
    int col = 0;
    if (mode == 'u') {                            /* la premiere, relativement aux autres */
        printf("%s,\n", t[0]->noms);
        for (int j = 0; j < t[0]->n; j++) {
            struct capacite *x = &t[0]->c[j], *y = NULL;
            for (int k = 1; k < nt && !y; k++) y = ic_trouve(t[k], x->nom);
            if (!y || y->type != x->type || strcmp(y->valeur, x->valeur)) { ic_mot(m, sizeof m, x, &o); ic_champ(m, &o, &col); }
        }
        for (int k = 1; k < nt; k++) for (int j = 0; j < t[k]->n; j++) if (!ic_trouve(t[0], t[k]->c[j].nom)) {
            int deja = 0;
            for (int q = 1; q < k; q++) deja |= ic_trouve(t[q], t[k]->c[j].nom) != NULL;
            if (deja) continue;
            snprintf(m, sizeof m, "%s@,", t[k]->c[j].nom); ic_champ(m, &o, &col);
        }
        for (int k = 1; k < nt; k++) { snprintf(m, sizeof m, "use=%s,", av[i + k]); ic_champ(m, &o, &col); }
        if (col) printf("\n");
        return 0;
    }
    if (mode == 'n') {
        for (unsigned j = 0; j < sizeof __ti_noms / sizeof *__ti_noms; j++) {
            int vu = 0;
            for (int k = 0; k < nt; k++) vu |= ic_trouve(t[k], __ti_noms[j].court) != NULL;
            if (!vu) { snprintf(m, sizeof m, "%s,", o.longs ? __ti_noms[j].long_ : __ti_noms[j].court); ic_champ(m, &o, &col); }
        }
        if (col) printf("\n");
        return 0;
    }
    for (int k = 1; k < nt; k++) {
        const char *na = n ? av[i] : defaut, *nb_ = n ? av[i + k] : defaut;
        printf(mode == 'c' ? "communes a %s et %s\n" : "comparaison de %s et %s\n", na, nb_);
        if (mode == 'c') {
            for (int j = 0; j < t[0]->n; j++) {
                struct capacite *x = &t[0]->c[j], *y = ic_trouve(t[k], x->nom);
                if (y && y->type == x->type && !strcmp(y->valeur, x->valeur) && x->type != '@') { ic_mot(m, sizeof m, x, &o); ic_champ(m, &o, &col); }
            }
            if (col) printf("\n"), col = 0;
            continue;
        }
        for (int q = 0; q < 2; q++) {
            TERMINAL *u = t[q ? k : 0], *v = t[q ? 0 : k];
            for (int j = 0; j < u->n; j++) {
                struct capacite *x = &u->c[j], *y = ic_trouve(v, x->nom);
                if ((q && y) || (y && y->type == x->type && !strcmp(y->valeur, x->valeur))) continue;
                struct capacite *cote[2] = { q ? NULL : x, q ? x : y };
                int genre = x->type;
                printf("\t%s: ", o.longs ? ic_long(x->nom) : x->nom);
                for (int s = 0; s < 2; s++) {                 /* absente : F, -1 ou chaine vide, selon le genre */
                    if (!cote[s]) printf("%s", genre == 'b' ? "F" : genre == 'n' ? "-1" : "''");
                    else if (cote[s]->type == 'b') printf("T");
                    else { ic_texte(m, sizeof m, cote[s]->valeur); printf("'%s'", m); }
                    printf(s ? ".\n" : ", ");
                }
            }
        }
    }
    return 0;
usage:
    dprintf(2, "usage: infocmp [-1] [-I|-L] [-d|-c|-n|-u] [-A dossier] [-B dossier] [-s d|i|l] [-w largeur] [type...]\n");
    return 2;
}
static int fait_untic(int ac, char **av)
{
    struct ic_opt o = { 1, 0, 60, 'i' };
    const char *nom = NULL, *fichier = NULL;
    int i = 1;
    if (i < ac && !strcmp(av[i], "-f")) { if (i + 1 >= ac) goto usage; fichier = av[i + 1]; i += 2; }
    else if (i < ac) nom = av[i++];
    if (i != ac) goto usage;
    TERMINAL *t;
    if (fichier) t = __ti_lit_compile(fichier);
    else {
        if (!nom) nom = getenv("TERM") && *getenv("TERM") ? getenv("TERM") : "noyau";
        t = __ti_charge(nom);
    }
    if (!t) { dprintf(2, "untic: %s: description introuvable\n", fichier ? fichier : nom); return 1; }
    qsort(t->c, t->n, sizeof *t->c, ic_ordre);
    ic_decrit(t, &o);
    return 0;
usage:
    dprintf(2, "usage: untic [-f fichier]\n       untic [type]\n");
    return 2;
}
