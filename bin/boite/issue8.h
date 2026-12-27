/* ln, readlink, realpath, timeout, gettext, ngettext, msgfmt, xgettext */
#include <libintl.h>

/* ---------- mkdir ---------- */
static int fait_mkdir(int ac, char **av)
{
    static const char *u = "mkdir [-p] [-m mode] repertoire...";
    int i = 1, p = 0; const char *mode = NULL;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'p') p = 1;
            else if (*o == 'm') { if (!(mode = valeur(o, &i, ac, av))) return usage(u); break; }
            else return usage(u);
        }
    }
    if (i >= ac) return usage(u);
    long m = -1;
    if (mode) {
        /* octal, ou clauses symboliques partant de a=rwx */
        char *f; m = strtol(mode, &f, 8);
        if (*f || m < 0 || m > 07777) {
            m = 0777;
            for (const char *s = mode; *s;) {
                int qui = 0;
                for (; *s && strchr("ugoa", *s); s++) qui |= *s == 'u' ? 04700 : *s == 'g' ? 02070 : *s == 'o' ? 01007 : 07777;
                if (!qui) qui = 07777;
                if (!*s || !strchr("+-=", *s)) return usage(u);
                char op = *s++; int droit = 0;
                for (; *s && strchr("rwxst", *s); s++) droit |= *s == 'r' ? 0444 : *s == 'w' ? 0222 : *s == 'x' ? 0111 : *s == 's' ? 06000 : 01000;
                if (op == '+') m |= droit & qui; else if (op == '-') m &= ~(droit & qui); else m = (m & ~qui) | (droit & qui);
                if (*s == ',') s++; else if (*s && !strchr("+-=", *s)) return usage(u);
            }
        }
    }
    for (; i < ac; i++) {
        if (p) {
            char t[PATH_MAX]; struct stat s;
            if (strlen(av[i]) >= sizeof t) { errno = ENAMETOOLONG; echec(av[i]); continue; }
            strcpy(t, av[i]);
            for (char *c = t + 1; *c; c++) if (*c == '/' && c[-1] != '/') {
                *c = 0;
                mode_t avant = umask(0); umask(avant & ~0300);     /* u+wx pour pouvoir continuer */
                if (mkdir(t, 0777) && errno != EEXIST) echec(t);
                umask(avant);
                *c = '/';
            }
            if (!stat(t, &s) && S_ISDIR(s.st_mode)) continue;
        }
        if (mkdir(av[i], 0777)) echec(av[i]);
        else if (m >= 0 && chmod(av[i], m)) echec(av[i]);
    }
    return erreur;
}

/* ---------- ln ---------- */
static int fait_ln(int ac, char **av)
{
    static const char *u = "ln [-fs] [-L|-P] source [cible] | source... repertoire";
    int i = 1, f = 0, sym = 0, suit = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'f') f = 1; else if (*o == 's') sym = 1; else if (*o == 'L') suit = 1; else if (*o == 'P') suit = 0;
            else return usage(u);
        }
    }
    if (i >= ac) return usage(u);
    struct stat s, d;
    const char *cible = ac - i > 1 ? av[ac - 1] : ".";
    int n = ac - i > 1 ? ac - i - 1 : 1;
    int dossier = !stat(cible, &s) && S_ISDIR(s.st_mode);
    if (n > 1 && !dossier) { dprintf(2, "ln: %s n'est pas un repertoire\n", cible); return 1; }
    for (int k = 0; k < n; k++) {
        const char *de = av[i + k];
        char *vers = dossier ? joint(cible, dernier(de)) : strdup(cible);
        char reel[PATH_MAX];
        const char *source = de;
        if (!sym && suit) { if (!(source = realpath(de, reel))) { echec(de); free(vers); continue; } }
        if (!lstat(vers, &d)) {
            if (!f) { errno = EEXIST; echec(vers); free(vers); continue; }
            /* ne pas detruire la source en remplacant la cible par elle-meme */
            if (!lstat(source, &s) && s.st_dev == d.st_dev && s.st_ino == d.st_ino) { dprintf(2, "ln: %s et %s : meme fichier\n", de, vers); erreur = 1; free(vers); continue; }
            if (unlink(vers)) { echec(vers); free(vers); continue; }
        }
        if (sym ? symlink(de, vers) : link(source, vers)) echec(vers);
        free(vers);
    }
    return erreur;
}

/* ---------- readlink et realpath ---------- */
static int fait_readlink(int ac, char **av)
{
    int i = 1, nu = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (strcmp(av[i], "-n")) return usage("readlink [-n] lien");
        nu = 1;
    }
    if (ac - i != 1) return usage("readlink [-n] lien");
    char t[PATH_MAX];
    ssize_t n = readlink(av[i], t, sizeof t - 1);
    if (n < 0) { echec(av[i]); return 1; }
    t[n] = 0;
    printf(nu ? "%s" : "%s\n", t);
    return 0;
}
static int fait_realpath(int ac, char **av)
{
    static const char *u = "realpath [-E|-e] fichier";
    int i = 1, strict = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (!strcmp(av[i], "-e")) strict = 1; else if (!strcmp(av[i], "-E")) strict = 0; else return usage(u);
    }
    if (ac - i != 1) return usage(u);
    char t[PATH_MAX], c[PATH_MAX];
    if (realpath(av[i], t)) { puts(t); return 0; }
    /* -E : seul le dernier composant peut manquer, apres avoir suivi les liens */
    if (!strict && errno == ENOENT && *av[i] && strlen(av[i]) < sizeof c) {
        strcpy(c, av[i]);
        for (int liens = 0; liens < 8; liens++) {
            size_t n = strlen(c);
            while (n > 1 && c[n - 1] == '/') c[--n] = 0;
            char cible[PATH_MAX], suite[PATH_MAX * 2];
            ssize_t l = readlink(c, cible, sizeof cible - 1);
            char *b = strrchr(c, '/');
            if (l >= 0) {                                /* recommencer depuis la cible du lien */
                cible[l] = 0;
                if (*cible == '/' || !b) snprintf(suite, sizeof suite, "%s", cible);
                else snprintf(suite, sizeof suite, "%.*s/%s", (int)(b - c), c, cible);
                if (strlen(suite) >= sizeof c) break;
                strcpy(c, suite);
                continue;
            }
            if (errno != ENOENT) break;
            const char *nom = b ? b + 1 : c, *parent = !b ? "." : b == c ? "/" : c;
            if (b) *b = 0;
            if (realpath(parent, t)) { printf("%s%s%s\n", t, strcmp(t, "/") ? "/" : "", nom); return 0; }
            break;
        }
        errno = ENOENT;
    }
    echec(av[i]);
    return 1;
}

/* ---------- timeout ---------- */
/* nombre decimal suivi de s, m, h ou d, en millisecondes ; -1 si incorrect */
static long long duree(const char *t)
{
    long long v = 0, m = 1000; int chiffres = 0;
    for (; isdigit(*t); t++, chiffres++) if (v < 100000000000LL) v = v * 10 + *t - '0';
    v *= 1000;
    if (*t == '.') { t++; for (int p = 100; isdigit(*t); t++, p /= 10, chiffres++) v += (*t - '0') * p; }
    if (!chiffres) return -1;
    if (*t == 'm') m = 60000, t++; else if (*t == 'h') m = 3600000, t++; else if (*t == 'd') m = 86400000, t++; else if (*t == 's') t++;
    return *t ? -1 : v / 1000 * m + v % 1000 * m / 1000;
}
static volatile int delai_recu;
static void delai_note(int s) { delai_recu = s; }
static int fait_timeout(int ac, char **av)
{
    static const char *u = "timeout [-fp] [-k duree] [-s signal] duree commande [argument...]";
    int i = 1, devant = 0, garde = 0, sig = SIGTERM; long long apres = 0, d;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'f') devant = 1; else if (*o == 'p') garde = 1;
            else if (*o == 'k' || *o == 's') {
                char l = *o, *v = valeur(o, &i, ac, av);
                if (!v) return usage(u), 125;
                if (l == 'k') { if ((apres = duree(v)) < 0) return usage(u), 125; }
                else {
                    char m[16]; int k = 0;
                    while (v[k] && k < 15) m[k] = toupper((unsigned char)v[k]), k++;
                    m[k] = 0;
                    if (v[k] || (sig = numero_signal(strncmp(m, "SIG", 3) ? m : m + 3)) <= 0) { dprintf(2, "timeout: signal inconnu : %s\n", v); return 125; }
                }
                break;
            } else return usage(u), 125;
        }
    }
    if (ac - i < 2 || (d = duree(av[i])) < 0) return usage(u), 125;
    i++;
    if (!devant) setpgid(0, 0);
    static const int relayes[] = { SIGHUP, SIGINT, SIGQUIT, SIGTERM, SIGALRM, SIGUSR1, SIGUSR2 };
    struct sigaction a, avant[7];
    memset(&a, 0, sizeof a); a.sa_handler = delai_note;
    for (int k = 0; k < 7; k++) {
        sigaction(relayes[k], &a, &avant[k]);
        if (avant[k].sa_handler == SIG_IGN) sigaction(relayes[k], &avant[k], NULL);
    }
    pid_t p = fork();
    if (p < 0) { echec("timeout"); return 125; }
    if (!p) {
        for (int k = 0; k < 7; k++) sigaction(relayes[k], &avant[k], NULL);
        execvp(av[i], av + i);
        int e = errno; echec(av[i]); _exit(e == ENOENT ? 127 : 126);
    }
    signal(SIGTTIN, SIG_IGN); signal(SIGTTOU, SIG_IGN);
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    long long debut = t.tv_sec * 1000LL + t.tv_nsec / 1000000, limite = d ? debut + d : 0;
    int st = 0, expire = 0, envoye = 0;
    for (;;) {
        pid_t r = waitpid(p, &st, WNOHANG);
        if (r == p) break;
        if (r < 0 && errno != EINTR) { echec("timeout"); return 125; }
        clock_gettime(CLOCK_MONOTONIC, &t);
        long long ici = t.tv_sec * 1000LL + t.tv_nsec / 1000000;
        int s = 0;
        if (delai_recu) s = delai_recu, delai_recu = 0;
        else if (limite && ici >= limite) {
            if (!envoye) s = sig, expire = 1, envoye = 1; else s = SIGKILL;
            limite = 0;
        }
        if (s) {
            if (expire && apres && !limite && s != SIGKILL) limite = ici + apres;
            /* au groupe entier, sauf -f ; timeout lui-meme doit survivre pour rendre compte */
            if (devant) kill(p, s);
            else if (s == SIGKILL) kill(0, s);               /* le groupe entier, timeout compris */
            else { struct sigaction ign, ancien; memset(&ign, 0, sizeof ign); ign.sa_handler = SIG_IGN; sigaction(s, &ign, &ancien); kill(0, s); sigaction(s, &ancien, NULL); }
            if (s != SIGKILL && s != SIGCONT) kill(p, SIGCONT);
        }
        struct timespec pause = { 0, 5000000 };
        nanosleep(&pause, NULL);
    }
    if (expire && !garde) return WIFSIGNALED(st) && WTERMSIG(st) == SIGKILL ? 128 + SIGKILL : 124;
    if (WIFSIGNALED(st)) { fflush(stdout); signal(WTERMSIG(st), SIG_DFL); raise(WTERMSIG(st)); return 128 + WTERMSIG(st); }
    return WEXITSTATUS(st);
}

/* ---------- gettext et ngettext ---------- */
/* sequences d'echappement de l'option -e */
static void deplie(const char *s, char *d)
{
    while (*s) {
        if (*s != '\\' || !s[1]) { *d++ = *s++; continue; }
        const char *k = strchr("abfnrtv\\", *++s);
        if (k && *k) { *d++ = "\a\b\f\n\r\t\v\\"[k - "abfnrtv\\"]; s++; }
        else if (*s >= '0' && *s <= '7') { int v = 0; for (int n = 0; n < 3 && *s >= '0' && *s <= '7'; n++) v = v * 8 + *s++ - '0'; *d++ = v; }
        else *d++ = '\\';
    }
    *d = 0;
}
static int fait_gettext(int ac, char **av, int pluriel)
{
    const char *u = pluriel ? "ngettext [-e|-E] [-d domaine] [domaine] msgid msgid_pluriel n" : "gettext [-eEns] [-d domaine] [domaine] msgid...";
    int i = 1, ech = 0, s = 0, nu = 0; const char *dom = getenv("TEXTDOMAIN");
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'e') ech = 1; else if (*o == 'E') ech = 0; else if (*o == 'n' && !pluriel) nu = 1; else if (*o == 's' && !pluriel) s = 1;
            else if (*o == 'd') { if (!(dom = valeur(o, &i, ac, av))) return usage(u); break; }
            else return usage(u);
        }
    }
    int reste = ac - i, sans = pluriel ? 3 : 1;
    if (!s && reste == sans + 1) dom = av[i++];
    else if (s ? reste < 1 : reste != sans) return usage(u);
    const char *dossier = getenv("TEXTDOMAINDIR");
    if (dom && *dom) { textdomain(dom); if (dossier && *dossier) bindtextdomain(dom, dossier); }
    static char t[3][4096];
    for (int k = 0; k < ac - i && k < (s ? ac : 2); k++) {
        const char *m = av[i + k];
        if (strlen(m) >= sizeof t[0]) { dprintf(2, "%s: message trop long\n", av[0]); return 1; }
        if (ech) deplie(m, t[k < 2 ? k : 0]);
        if (!s) continue;
        const char *x = ech ? t[k < 2 ? k : 0] : m;
        printf("%s%s", k ? " " : "", dom && *dom ? gettext(x) : x);
    }
    if (s) { if (!nu) putchar('\n'); return 0; }
    const char *a = ech ? t[0] : av[i];
    if (pluriel) {
        char *f; unsigned long n = strtoul(av[i + 2], &f, 10);
        if (!*av[i + 2] || *f) return usage(u);
        const char *b = ech ? t[1] : av[i + 1];
        fputs(dom && *dom ? ngettext(a, b, n) : n == 1 ? a : b, stdout);
    } else fputs(dom && *dom ? gettext(a) : a, stdout);
    return 0;
}

/* ---------- lecture d'un fichier .po, commune a msgfmt et xgettext -j ---------- */
struct tampon { char *d; size_t n, cap; };
static void ajoute(struct tampon *t, const char *s, size_t n)
{
    if (t->n + n + 1 > t->cap) { t->cap = (t->n + n + 1) * 2 + 32; t->d = realloc(t->d, t->cap); if (!t->d) exit(2); }
    memcpy(t->d + t->n, s, n); t->n += n; t->d[t->n] = 0;
}
/* cle : contexte \004 msgid [\0 msgid_plural] ; texte : formes separees par des zeros */
struct message { char *cle, *texte; size_t lc, lt; int flou, formes, format_c; char dom[64]; int ligne; };
struct po { struct message *m; int n, cap; const char *fichier; int ligne, fautes; };
static void po_faute(struct po *p, int ligne, const char *quoi) { dprintf(2, "%s:%d: %s\n", p->fichier, ligne, quoi); p->fautes++; erreur = 1; }
/* chaine entre guillemets, ajoutee a t */
static int po_chaine(const char *s, struct tampon *t)
{
    while (isspace(*s)) s++;
    if (*s++ != '"') return -1;
    for (; *s && *s != '"'; s++) {
        char c = *s;
        if (c == '\\') {
            const char *k;
            c = *++s;
            if (!c) return -1;
            if ((k = strchr("abfnrtv", c))) c = "\a\b\f\n\r\t\v"[k - "abfnrtv"];
            else if (c >= '0' && c <= '7') { int v = 0; for (int n = 0; n < 3 && *s >= '0' && *s <= '7'; n++) v = v * 8 + *s++ - '0'; c = v; s--; }
            else if (c == 'x' && isxdigit(s[1])) { int v = 0; while (isxdigit(s[1])) { int x = *++s; v = v * 16 + (isdigit(x) ? x - '0' : (x | 32) - 'a' + 10); } c = v; }
        }
        ajoute(t, &c, 1);
    }
    if (*s++ != '"') return -1;
    while (isspace(*s)) s++;
    return *s ? -1 : 0;
}
struct entree_po { struct tampon ctx, id, idp, str; int a_ctx, a_id, a_idp, a_str, flou, c, ligne; char *courant; };
static void po_range(struct po *p, struct entree_po *e, const char *dom)
{
    if (!e->a_id && !e->a_str) { e->flou = e->c = 0; return; }
    if (!e->a_id || !e->a_str) po_faute(p, e->ligne, "entree incomplete");
    else {
        struct tampon cle = { 0 };
        if (e->a_ctx) { ajoute(&cle, e->ctx.d ? e->ctx.d : "", e->ctx.n); ajoute(&cle, "\004", 1); }
        ajoute(&cle, e->id.d ? e->id.d : "", e->id.n);
        if (e->a_idp) { ajoute(&cle, "", 1); ajoute(&cle, e->idp.d ? e->idp.d : "", e->idp.n); }
        if (!cle.d) ajoute(&cle, "", 0);
        if (!e->str.d) ajoute(&e->str, "", 0);
        if (p->n == p->cap) { p->cap = p->cap * 2 + 64; p->m = realloc(p->m, p->cap * sizeof *p->m); if (!p->m) exit(2); }
        struct message *m = &p->m[p->n];
        *m = (struct message){ .cle = cle.d, .texte = e->str.d, .lc = cle.n, .lt = e->str.n, .flou = e->flou, .formes = e->a_str, .format_c = e->c, .ligne = e->ligne };
        snprintf(m->dom, sizeof m->dom, "%s", dom);
        for (int i = 0; i < p->n; i++)
            if (!strcmp(p->m[i].cle, m->cle) && !strcmp(p->m[i].dom, m->dom)) { po_faute(p, e->ligne, "msgid defini deux fois"); break; }
        p->n++;
        e->str = (struct tampon){ 0 };
    }
    e->ctx.n = e->id.n = e->idp.n = e->str.n = 0;
    e->a_ctx = e->a_id = e->a_idp = e->a_str = e->flou = e->c = 0;
}
static int po_mot(const char **s, const char *m)
{
    size_t n = strlen(m);
    if (strncmp(*s, m, n) || !(isspace((*s)[n]) || (*s)[n] == '"')) return 0;
    *s += n;
    return 1;
}
static void po_lit(struct po *p, const char *fichier)
{
    FILE *f = ouvre(fichier);
    if (!f) { p->fautes++; return; }
    p->fichier = fichier; p->ligne = 0;
    struct entree_po e = { 0 }; struct tampon *ou = NULL; char dom[64] = "", *l = NULL; size_t cap = 0;
    while (ligne_de(f, &l, &cap)) {
        const char *s = l;
        p->ligne++;
        while (isspace(*s)) s++;
        if (!*s) continue;
        if (*s == '#') {
            if (e.a_str) po_range(p, &e, dom), ou = NULL;
            if (s[1] == ',') { if (strstr(s, "fuzzy")) e.flou = 1; if (strstr(s, "c-format") && !strstr(s, "no-c-format")) e.c = 1; }
            continue;
        }
        if (e.a_str && (!strncmp(s, "msgctxt", 7) || !strncmp(s, "domain", 6) || (po_mot(&(const char *){ s }, "msgid")))) po_range(p, &e, dom), ou = NULL;
        if (po_mot(&s, "domain")) {
            struct tampon t = { 0 };
            if (po_chaine(s, &t)) po_faute(p, p->ligne, "domaine incorrect");
            else snprintf(dom, sizeof dom, "%s", t.d ? t.d : "");
            free(t.d); ou = NULL; continue;
        }
        if (po_mot(&s, "msgctxt")) ou = &e.ctx, e.a_ctx = 1, e.ligne = p->ligne;
        else if (po_mot(&s, "msgid_plural")) ou = &e.idp, e.a_idp = 1;
        else if (po_mot(&s, "msgid")) { ou = &e.id; e.a_id = 1; e.ligne = p->ligne; }
        else if (!strncmp(s, "msgstr[", 7)) {
            char *fin; long k = strtol(s + 7, &fin, 10);
            if (*fin != ']' || k != e.a_str || !e.a_idp) po_faute(p, p->ligne, "msgstr[n] inattendu");
            if (e.a_str) ajoute(&e.str, "", 1);
            s = *fin == ']' ? fin + 1 : fin; ou = &e.str; e.a_str++;
        } else if (po_mot(&s, "msgstr")) {
            if (e.a_idp) po_faute(p, p->ligne, "msgstr[0] attendu");
            ou = &e.str; e.a_str = 1;
        } else if (*s != '"' || !ou) { po_faute(p, p->ligne, "ligne incomprise"); continue; }
        if (po_chaine(s, ou)) po_faute(p, p->ligne, "chaine incorrecte");
    }
    po_range(p, &e, dom);
    free(l); ferme(f);
}

/* ---------- msgfmt ---------- */
/* suite des conversions d'un format printf, pour comparer msgid et msgstr */
static void conversions(const char *s, char *d, size_t n)
{
    size_t k = 0;
    while ((s = strchr(s, '%'))) {
        s++;
        if (*s == '%') { s++; continue; }
        s += strspn(s, "-+ #0123456789.$*'");
        while (*s && strchr("hljztL", *s) && k + 1 < n) d[k++] = *s++;
        if (*s && k + 1 < n) d[k++] = *s++;
    }
    d[k] = 0;
}
static void po_controle(struct po *p)
{
    unsigned long npl = 0;
    for (int i = 0; i < p->n; i++)
        if (!p->m[i].cle[0]) { const char *x = strstr(p->m[i].texte, "nplurals="); if (x) npl = strtoul(x + 9, NULL, 10); }
    for (int i = 0; i < p->n; i++) {
        struct message *m = &p->m[i];
        if (!m->cle[0] || m->flou) continue;
        const char *id = m->cle, *t = m->texte;
        if (strlen(m->cle) < m->lc && npl && (unsigned long)m->formes != npl) po_faute(p, m->ligne, "nombre de formes different de nplurals");
        if (strlen(m->cle) < m->lc) id = m->cle + strlen(m->cle) + 1;
        for (int k = 0; k < m->formes; k++, t += strlen(t) + 1) {
            size_t a = strlen(id), b = strlen(t);
            if (!b) continue;
            if ((*id == '\n') != (*t == '\n')) po_faute(p, m->ligne, "msgid et msgstr ne commencent pas tous deux par un saut de ligne");
            if ((a && id[a - 1] == '\n') != (t[b - 1] == '\n')) po_faute(p, m->ligne, "msgid et msgstr ne finissent pas tous deux par un saut de ligne");
            if (m->format_c) {
                char x[64], y[64]; conversions(id, x, sizeof x); conversions(t, y, sizeof y);
                if (strcmp(x, y)) po_faute(p, m->ligne, "conversions de format differentes");
            }
        }
    }
}
static int mo_ordre(const void *a, const void *b) { return strcmp((*(struct message *const *)a)->cle, (*(struct message *const *)b)->cle); }
static void mot_le(FILE *f, unsigned long v) { for (int i = 0; i < 4; i++, v >>= 8) fputc(v & 255, f); }
static int mo_ecrit(const char *chemin, struct message **v, int n)
{
    FILE *f = strcmp(chemin, "-") ? fopen(chemin, "w") : stdout;
    if (!f) { echec(chemin); return -1; }
    unsigned long o = 28, t = o + 8UL * n, pos = t + 8UL * n;
    mot_le(f, 0x950412de); mot_le(f, 0); mot_le(f, n); mot_le(f, o); mot_le(f, t); mot_le(f, 0); mot_le(f, pos);
    for (int i = 0; i < n; i++) { mot_le(f, v[i]->lc); mot_le(f, pos); pos += v[i]->lc + 1; }
    for (int i = 0; i < n; i++) { mot_le(f, v[i]->lt); mot_le(f, pos); pos += v[i]->lt + 1; }
    for (int i = 0; i < n; i++) fwrite(v[i]->cle, 1, v[i]->lc + 1, f);
    for (int i = 0; i < n; i++) fwrite(v[i]->texte, 1, v[i]->lt + 1, f);
    int r = fflush(f) || ferror(f);
    if (f != stdout) fclose(f);
    if (r) echec(chemin);
    return r ? -1 : 0;
}
static int fait_msgfmt(int ac, char **av)
{
    static const char *u = "msgfmt [-cfSv] [-D repertoire] [-o fichier] fichier.po...";
    static struct po p;
    int i = 1, controle = 0, flous = 0, suffixe = 0, bavard = 0; const char *sortie = NULL, *dossier = NULL;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'c') controle = 1; else if (*o == 'f') flous = 1; else if (*o == 'S') suffixe = 1; else if (*o == 'v') bavard = 1;
            else if (*o == 'D' || *o == 'o') {
                char l = *o, *v = valeur(o, &i, ac, av);
                if (!v) return usage(u);
                if (l == 'D') dossier = v; else sortie = v;
                break;
            } else return usage(u);
        }
    }
    if (i >= ac) return usage(u);
    for (; i < ac; i++) {
        char t[PATH_MAX];
        const char *nom = av[i];
        if (dossier && *nom != '/' && strcmp(nom, "-")) { snprintf(t, sizeof t, "%s/%s", dossier, nom); nom = strdup(t); }
        po_lit(&p, nom);
    }
    if (controle) po_controle(&p);
    if (p.fautes) return 1;
    struct message **v = malloc((p.n + 1) * sizeof *v);
    char *fait = calloc(p.n + 1, 1);
    if (!v || !fait) return 2;
    int traduits = 0, flou = 0, vides = 0;
    for (int k = 0; k < p.n; k++) {
        struct message *m = &p.m[k];
        if (!m->cle[0]) continue;
        if (m->flou) flou++; else if (!m->texte[0]) vides++; else traduits++;
    }
    /* un fichier par domaine ; avec -o, les directives domain sont ignorees */
    int ecrits = 0;
    for (int d = 0; d < p.n || (!p.n && !ecrits); d++) {
        if (p.n && fait[d]) continue;
        const char *dom = p.n ? p.m[d].dom : "";
        int n = 0;
        for (int k = d; k < p.n; k++) {
            if (!sortie && strcmp(p.m[k].dom, dom)) continue;
            fait[k] = 1;
            struct message *m = &p.m[k];
            if (m->texte[0] && (!m->flou || flous || !m->cle[0])) v[n++] = m;
        }
        qsort(v, n, sizeof *v, mo_ordre);
        for (int k = 1; k < n; k++)
            if (!strcmp(v[k - 1]->cle, v[k]->cle)) { memmove(v + k, v + k + 1, (n - k - 1) * sizeof *v); n--; k--; }
        char chemin[PATH_MAX];
        const char *base = sortie ? sortie : *dom ? dom : "messages";
        size_t l = strlen(base);
        int a_mo = l > 3 && !strcmp(base + l - 3, ".mo");
        snprintf(chemin, sizeof chemin, "%s%s", base, strcmp(base, "-") && !a_mo && (suffixe || !sortie) ? ".mo" : "");
        if (mo_ecrit(chemin, v, n)) return 1;
        ecrits++;
    }
    if (bavard) dprintf(2, "%d messages traduits, %d flous, %d non traduits\n", traduits, flou, vides);
    return erreur;
}

/* ---------- xgettext : releve des messages d'un source C ---------- */
struct releve { char *ctx, *id, *idp, *ou; };
static struct { struct releve *v; int n, cap; } releves;
static struct { const char *nom; int id, idp; } cles[32] = {
    { "gettext", 1, 0 }, { "dgettext", 2, 0 }, { "dcgettext", 2, 0 }, { "ngettext", 1, 2 }, { "dngettext", 2, 3 }, { "dcngettext", 2, 3 } };
static int nb_cles = 6;
/* les chaines restent sous leur forme source : les echappements du C sont ceux des fichiers .po */
static void releve_note(const char *id, const char *idp, const char *fichier, int ligne)
{
    char ou[PATH_MAX + 16]; snprintf(ou, sizeof ou, "#: %s:%d\n", fichier, ligne);
    for (int i = 0; i < releves.n; i++)
        if (!strcmp(releves.v[i].id, id)) {
            struct tampon t = { 0 };
            ajoute(&t, releves.v[i].ou, strlen(releves.v[i].ou)); ajoute(&t, ou, strlen(ou));
            releves.v[i].ou = t.d;
            if (idp && !releves.v[i].idp) releves.v[i].idp = strdup(idp);
            return;
        }
    if (releves.n == releves.cap) { releves.cap = releves.cap * 2 + 64; releves.v = realloc(releves.v, releves.cap * sizeof *releves.v); if (!releves.v) exit(2); }
    releves.v[releves.n++] = (struct releve){ NULL, strdup(id), idp ? strdup(idp) : NULL, strdup(ou) };
}
static void source_c(const char *fichier, int tout)
{
    FILE *f = ouvre(fichier);
    if (!f) return;
    struct tampon s = { 0 }; int c;
    while ((c = getc(f)) != EOF) { char o = c; if (o) ajoute(&s, &o, 1); }
    ferme(f);
    if (!s.d) return;
    /* appel en cours d'analyse */
    int cle = -1, arg = 0, par = 0, ligne = 1, lcle = 0;
    struct tampon id = { 0 }, idp = { 0 };
    for (char *p = s.d; *p;) {
        if (*p == '\n') { ligne++; p++; }
        else if (isspace(*p)) p++;
        else if (p[0] == '/' && p[1] == '/') while (*p && *p != '\n') p++;
        else if (p[0] == '/' && p[1] == '*') {
            for (p += 2; *p && !(p[0] == '*' && p[1] == '/'); p++) ligne += *p == '\n';
            if (*p) p += 2;
        } else if (*p == '"' || *p == '\'') {
            char q = *p++, *debut = p;
            while (*p && *p != q && *p != '\n') p += *p == '\\' && p[1] ? 2 : 1;
            size_t n = p - debut;
            if (*p == q) p++;
            if (q != '"') continue;
            if (tout) { char *t = strndup(debut, n); if (*t) releve_note(t, NULL, fichier, ligne); free(t); }
            else if (cle >= 0 && par == 1) {
                if (arg == cles[cle].id) ajoute(&id, debut, n), lcle = ligne;
                else if (arg == cles[cle].idp) ajoute(&idp, debut, n);
            }
        } else if (isalpha(*p) || *p == '_') {
            char *debut = p;
            while (isalnum(*p) || *p == '_') p++;
            if (cle < 0 && !tout) {
                char *q = p; while (isspace(*q)) q++;
                if (*q != '(') continue;
                for (int k = 0; k < nb_cles; k++)
                    if (strlen(cles[k].nom) == (size_t)(p - debut) && !memcmp(cles[k].nom, debut, p - debut)) {
                        cle = k; arg = 1; par = 1; id.n = idp.n = 0; p = q + 1; break;
                    }
            }
        } else {
            if (cle >= 0) {
                if (*p == '(') par++;
                else if (*p == ',' && par == 1) arg++;
                else if (*p == ')' && !--par) {
                    if (id.n) releve_note(id.d, idp.n ? idp.d : NULL, fichier, lcle);
                    cle = -1;
                }
            }
            p++;
        }
    }
    free(s.d); free(id.d); free(idp.d);
}
/* la chaine decodee, pour comparer avec un fichier existant */
static int deja_present(const struct po *p, const char *brut)
{
    struct tampon q = { 0 }, t = { 0 };
    ajoute(&q, "\"", 1); ajoute(&q, brut, strlen(brut)); ajoute(&q, "\"", 1);
    int r = 0;
    if (!po_chaine(q.d, &t))
        for (int i = 0; i < p->n && !r; i++) r = !strcmp(p->m[i].cle, t.d ? t.d : "");
    free(q.d); free(t.d);
    return r;
}
static int fait_xgettext(int ac, char **av)
{
    static const char *u = "xgettext [-ajn] [-d domaine] [-K mot[:i[,j]]] [-p repertoire] [-x exclus] fichier.c...";
    int i = 1, tout = 0, joint_ = 0, numeros = 0; const char *dom = "messages", *dossier = NULL, *exclus_ = NULL;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'a') tout = 1; else if (*o == 'j') joint_ = 1; else if (*o == 'n') numeros = 1;
            else if (*o == 'd' || *o == 'p' || *o == 'K' || *o == 'k' || *o == 'x') {
                char l = *o, *v = valeur(o, &i, ac, av);
                if (!v) return usage(u);
                if (l == 'd') dom = v; else if (l == 'p') dossier = v; else if (l == 'x') exclus_ = v;
                else if (!*v) nb_cles = 0;
                else if (nb_cles < 32) {
                    char *m = strdup(v), *x = strchr(m, ':');
                    int a = 1, b = 0;
                    if (x) { *x++ = 0; a = atoi(x); char *y = strchr(x, ','); if (y) b = atoi(y + 1); }
                    cles[nb_cles].nom = m; cles[nb_cles].id = a; cles[nb_cles].idp = b; nb_cles++;
                }
                break;
            } else return usage(u);
        }
    }
    if (i >= ac) return usage(u);
    for (; i < ac; i++) source_c(av[i], tout);
    if (erreur) return 1;
    char chemin[PATH_MAX];
    snprintf(chemin, sizeof chemin, "%s%s%s.po", dossier ? dossier : "", dossier ? "/" : "", dom);
    static struct po avant; struct stat st;
    int complete = joint_ && !stat(chemin, &st);
    if (complete) { po_lit(&avant, chemin); if (avant.fautes) return 1; }
    static struct po exclus;
    if (exclus_) { po_lit(&exclus, exclus_); if (exclus.fautes) return 1; }
    FILE *f = fopen(chemin, complete ? "a" : "w");
    if (!f) { echec(chemin); return 1; }
    for (int k = 0, premier = !complete; k < releves.n; k++) {
        struct releve *r = &releves.v[k];
        if (!*r->id || (complete && deja_present(&avant, r->id)) || (exclus_ && deja_present(&exclus, r->id))) continue;
        if (!premier) fputc('\n', f);
        premier = 0;
        if (numeros) fputs(r->ou, f);
        fprintf(f, "msgid \"%s\"\n", r->id);
        if (r->idp) fprintf(f, "msgid_plural \"%s\"\nmsgstr[0] \"\"\nmsgstr[1] \"\"\n", r->idp);
        else fputs("msgstr \"\"\n", f);
    }
    if (ferror(f) | fclose(f)) { echec(chemin); return 1; }
    return 0;
}
