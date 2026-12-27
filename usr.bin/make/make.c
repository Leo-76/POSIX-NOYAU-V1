/* make : met a jour des fichiers d'apres un makefile (les taches sont faites une par une) */
#include <libc.h>
#include <posix.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <utime.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include "../elf64.h"

static void arret(const char *fmt, const char *a) { fputs("make: ", stderr); fprintf(stderr, fmt, a); fputc('\n', stderr); exit(2); }
static void *mem(void *p, size_t n) { if (!(p = realloc(p, n ? n : 1))) arret("%s", "memoire insuffisante"); return p; }
static char *copie(const char *s, size_t n) { char *d = mem(NULL, n + 1); memcpy(d, s, n); d[n] = 0; return d; }
#define dup_(s) copie(s, strlen(s))
typedef struct { char *p; size_t n, cap; } Texte;
static void ajoute(Texte *t, const char *s, size_t n)
{
    if (t->n + n + 1 > t->cap) t->p = mem(t->p, t->cap = (t->n + n) * 2 + 32);
    memcpy(t->p + t->n, s, n); t->n += n; t->p[t->n] = 0;
}
static void chaine(Texte *t, const char *s) { ajoute(t, s, strlen(s)); }
typedef struct { char **l; int n, cap; } Liste;
static void pousse(Liste *l, const char *s)
{
    if (l->n == l->cap) l->l = mem(l->l, (l->cap = l->cap * 2 + 8) * sizeof *l->l);
    l->l[l->n++] = dup_(s);
}
static int contient(const Liste *l, const char *s) { for (int i = 0; i < l->n; i++) if (!strcmp(l->l[i], s)) return 1; return 0; }

static int opt_e, opt_i, opt_k, opt_n, opt_p, opt_q, opt_r, opt_s, opt_t;

/* ---------- macros ---------- */
enum { O_INTERNE = 1, O_ENV, O_FICHIER, O_ENV_FORT, O_MAKEFLAGS, O_COMMANDE };
typedef struct macro { char *nom, *valeur; int immediate, origine; struct macro *s; } Macro;
static Macro *macros;
static Macro *cherche_macro(const char *n) { for (Macro *m = macros; m; m = m->s) if (!strcmp(m->nom, n)) return m; return NULL; }
static void pose(const char *n, const char *v, int immediate, int origine)
{
    Macro *m = cherche_macro(n);
    if (m && m->origine > origine) return;
    if (!m) { m = mem(NULL, sizeof *m); *m = (Macro){ dup_(n), NULL, 0, 0, macros }; macros = m; }
    char *a = dup_(v);
    free(m->valeur); m->valeur = a; m->immediate = immediate; m->origine = origine;
}

/* macros internes de la regle en cours */
typedef struct { const char *cible, *membre, *source, *radical; const Liste *deps, *recentes; } Contexte;
static void etend(const char *s, const Contexte *c, Texte *r, int prof);
static char *etendu(const char *s, const Contexte *c) { Texte t = { 0 }; ajoute(&t, "", 0); etend(s, c, &t, 0); return t.p; }
/* la partie dossier ou fichier de chaque mot */
static void partie(const char *v, int dossier, Texte *r)
{
    int premier = 1;
    while (*v) {
        while (isspace((unsigned char)*v)) v++;
        size_t n = strcspn(v, " \t");
        if (!n) break;
        const char *b = NULL;
        for (size_t i = 0; i < n; i++) if (v[i] == '/') b = v + i;
        if (!premier) chaine(r, " ");
        premier = 0;
        if (dossier) { if (!b) chaine(r, "."); else ajoute(r, v, b == v ? 1 : b - v); }
        else if (b) ajoute(r, b + 1, n - (b + 1 - v)); else ajoute(r, v, n);
        v += n;
    }
}
/* chaque mot : suffixe remplace, ou motif %  */
static void substitue(const char *v, const char *de, const char *vers, Texte *r)
{
    const char *pd = strchr(de, '%'), *pv = strchr(vers, '%');
    int premier = 1;
    while (*v) {
        while (isspace((unsigned char)*v)) v++;
        size_t n = strcspn(v, " \t\n");
        if (!n) break;
        if (!premier) chaine(r, " ");
        premier = 0;
        if (pd) {
            size_t a = pd - de, b = strlen(pd + 1);
            if (n >= a + b && !strncmp(v, de, a) && !strncmp(v + n - b, pd + 1, b)) {
                if (pv) { ajoute(r, vers, pv - vers); ajoute(r, v + a, n - a - b); chaine(r, pv + 1); }
                else chaine(r, vers);
            } else ajoute(r, v, n);
        } else {
            size_t l = strlen(de);
            if (n >= l && !strncmp(v + n - l, de, l)) { ajoute(r, v, n - l); chaine(r, vers); }
            else ajoute(r, v, n);
        }
        v += n;
    }
}
static void valeur_de(const char *nom, const Contexte *c, Texte *r, int prof)
{
    char d = 0;
    if (strchr("@%?<*^+", *nom) && *nom && (!nom[1] || ((nom[1] == 'D' || nom[1] == 'F') && !nom[2]))) {
        if (!c) return;
        d = nom[1];
        Texte v = { 0 };
        ajoute(&v, "", 0);
        const char *x = NULL;
        if (*nom == '@') x = c->cible;
        else if (*nom == '%') x = c->membre;
        else if (*nom == '<') x = c->source;
        else if (*nom == '*') x = c->radical;
        else {
            const Liste *l = *nom == '?' ? c->recentes : c->deps;
            Liste vus = { 0 };
            for (int i = 0; l && i < l->n; i++) {
                if (*nom == '^' && contient(&vus, l->l[i])) continue;
                pousse(&vus, l->l[i]);
                if (v.n) chaine(&v, " ");
                chaine(&v, l->l[i]);
            }
        }
        if (x) chaine(&v, x);
        if (d) partie(v.p, d == 'D', r); else chaine(r, v.p);
        free(v.p);
        return;
    }
    Macro *m = cherche_macro(nom);
    if (!m) return;
    if (m->immediate) chaine(r, m->valeur); else etend(m->valeur, c, r, prof + 1);
}
static void etend(const char *s, const Contexte *c, Texte *r, int prof)
{
    if (prof > 40) arret("%s", "macro qui se contient elle-meme");
    while (*s) {
        if (*s != '$') { ajoute(r, s++, 1); continue; }
        s++;
        if (*s == '$') { ajoute(r, s++, 1); continue; }
        if (!*s) break;
        if (*s != '(' && *s != '{') {
            char n[2] = { *s++, 0 };
            valeur_de(n, c, r, prof);
            continue;
        }
        char ouvre = *s++, ferme = ouvre == '(' ? ')' : '}';
        const char *d = s;
        for (int p = 1; *s; s++) if (*s == ouvre) p++; else if (*s == ferme && !--p) break;
        char *corps = copie(d, s - d);
        if (*s) s++;
        Texte dedans = { 0 };
        ajoute(&dedans, "", 0);
        etend(corps, c, &dedans, prof + 1);                 /* noms composes */
        free(corps);
        char *deux = strchr(dedans.p, ':'), *egal = deux ? strchr(deux, '=') : NULL;
        if (egal) {
            *deux = 0; *egal = 0;
            Texte v = { 0 };
            ajoute(&v, "", 0);
            valeur_de(dedans.p, c, &v, prof);
            substitue(v.p, deux + 1, egal + 1, r);
            free(v.p);
        } else valeur_de(dedans.p, c, r, prof);
        free(dedans.p);
    }
}

/* ---------- regles ---------- */
typedef struct cible {
    char *nom;
    Liste deps, cmds;
    int precieux, muet, tolere, factice;
    int etat;                       /* 0 a voir, 1 en cours, 2 a jour, 3 echec */
    int refait, declaree;           /* apparait a gauche d'une regle */
    struct cible *s;
} Cible;
static Cible *cibles, *fin_cibles;
static Liste suffixes;
static Cible *premiere;
static Cible *cherche(const char *n, int cree)
{
    for (Cible *c = cibles; c; c = c->s) if (!strcmp(c->nom, n)) return c;
    if (!cree) return NULL;
    Cible *c = mem(NULL, sizeof *c);
    memset(c, 0, sizeof *c);
    c->nom = dup_(n);
    if (fin_cibles) fin_cibles->s = c; else cibles = c;
    return fin_cibles = c;
}
/* ".s1.s2" ou ".s1" avec des suffixes connus */
static int est_inference(const char *n)
{
    if (*n != '.' || strchr(n, '/')) return 0;
    for (int i = 0; i < suffixes.n; i++) {
        size_t l = strlen(suffixes.l[i]);
        if (strncmp(n, suffixes.l[i], l)) continue;
        if (!n[l] || contient(&suffixes, n + l)) return 1;
    }
    return 0;
}

/* ---------- lecture des makefiles ---------- */
static const char *au_sommet(const char *s, const char *chercher)
{
    for (int p = 0; *s; s++) {
        if (*s == '$' && (s[1] == '(' || s[1] == '{')) { p++; s++; }
        else if ((*s == ')' || *s == '}') && p) p--;
        else if (!p && strchr(chercher, *s)) return s;
    }
    return NULL;
}
static void mots(const char *s, Liste *l)
{
    while (*s) {
        while (isspace((unsigned char)*s)) s++;
        const char *d = s;
        int p = 0;
        while (*s && (p || !isspace((unsigned char)*s))) { if (*s == '(') p++; else if (*s == ')' && p) p--; s++; }
        if (s == d) break;
        char *m = copie(d, s - d), *par = strchr(m, '(');
        if (par && m[strlen(m) - 1] == ')' && strchr(par, ' ')) {      /* lib(a.o b.o) */
            char *q = par + 1;
            m[strlen(m) - 1] = 0;
            for (char *x = strtok(q, " \t"); x; x = strtok(NULL, " \t")) {
                char t[1024];
                snprintf(t, sizeof t, "%.*s(%s)", (int)(par - m), m, x);
                pousse(l, t);
            }
        } else pousse(l, m);
        free(m);
    }
}
static char *resultat_de(const char *commande)
{
    int t[2];
    Texte r = { 0 };
    ajoute(&r, "", 0);
    if (pipe(t)) arret("%s", "tube impossible");
    fflush(stdout);
    pid_t p = fork();
    if (p < 0) arret("%s", "fork impossible");
    if (!p) {
        dup2(t[1], 1); close(t[0]); close(t[1]);
        execl("/bin/sh", "sh", "-c", commande, (char *)NULL);
        _exit(127);
    }
    close(t[1]);
    char b[512];
    ssize_t n;
    while ((n = read(t[0], b, sizeof b)) > 0) ajoute(&r, b, n);
    close(t[0]);
    waitpid(p, NULL, 0);
    if (r.n && r.p[r.n - 1] == '\n') r.p[--r.n] = 0;
    for (size_t i = 0; i < r.n; i++) if (r.p[i] == '\n') r.p[i] = ' ';
    char *d = r.p;
    while (isspace((unsigned char)*d)) d++;
    return d;
}
static void definition(char *s, char *egal, int origine)
{
    char *fin = egal, op = '=';
    if (egal > s && strchr("+?!", egal[-1])) { op = egal[-1]; fin = egal - 1; }
    else if (egal > s && egal[-1] == ':') {
        fin = egal - 1;
        while (fin > s && fin[-1] == ':') fin--;
        op = egal - fin >= 3 ? '3' : ':';
    }
    *fin = 0;
    char *nom = etendu(s, NULL), *v = egal + 1;
    while (isspace((unsigned char)*nom)) nom++;
    for (char *e = nom + strlen(nom); e > nom && isspace((unsigned char)e[-1]); ) *--e = 0;
    while (*v == ' ' || *v == '\t') v++;
    for (char *e = v + strlen(v); e > v && (e[-1] == ' ' || e[-1] == '\t'); ) *--e = 0;
    if (!*nom) arret("%s", "nom de macro vide");
    Macro *m = cherche_macro(nom);
    if (op == ':') pose(nom, etendu(v, NULL), 1, origine);
    else if (op == '3') pose(nom, etendu(v, NULL), 0, origine);
    else if (op == '!') pose(nom, resultat_de(etendu(v, NULL)), 0, origine);
    else if (op == '?') { if (!m) pose(nom, v, 0, origine); }
    else if (op == '+' && m) {
        Texte t = { 0 };
        chaine(&t, m->valeur); chaine(&t, " "); chaine(&t, m->immediate ? etendu(v, NULL) : v);
        pose(nom, t.p, m->immediate, origine);
        free(t.p);
    } else pose(nom, v, 0, origine);
}
static void lit_makefile(const char *nom, int optionnel);
static Cible *regle[256];           /* cibles de la regle en cours de lecture */
static int nregle, commandes_vues;
static void commande(const char *s)
{
    if (!commandes_vues) {                      /* une seconde regle avec des commandes remplace la premiere */
        for (int i = 0; i < nregle; i++) regle[i]->cmds.n = 0;
        commandes_vues = 1;
    }
    for (int i = 0; i < nregle; i++) pousse(&regle[i]->cmds, s);
}
static void ligne_regle(char *s, const char *deux)
{
    char *gauche = copie(s, deux - s);
    const char *reste = deux + 1;
    if (*reste == ':') reste++;
    const char *pv = au_sommet(reste, ";");
    char *droite = copie(reste, pv ? (size_t)(pv - reste) : strlen(reste));
    Liste g = { 0 }, d = { 0 };
    mots(etendu(gauche, NULL), &g);
    mots(etendu(droite, NULL), &d);
    nregle = 0; commandes_vues = 0;
    for (int i = 0; i < g.n; i++) {
        const char *t = g.l[i];
        if (!strcmp(t, ".SUFFIXES")) { if (!d.n) suffixes.n = 0; for (int k = 0; k < d.n; k++) pousse(&suffixes, d.l[k]); continue; }
        if (!strcmp(t, ".POSIX") || !strcmp(t, ".NOTPARALLEL") || !strcmp(t, ".WAIT") || !strcmp(t, ".SCCS_GET")) continue;
        if (!strcmp(t, ".PHONY")) { for (int k = 0; k < d.n; k++) cherche(d.l[k], 1)->factice = 1; continue; }
        if (!strcmp(t, ".PRECIOUS")) { if (!d.n) for (Cible *c = cibles; c; c = c->s) c->precieux = 1; for (int k = 0; k < d.n; k++) cherche(d.l[k], 1)->precieux = 1; continue; }
        if (!strcmp(t, ".IGNORE")) { if (!d.n) opt_i = 1; for (int k = 0; k < d.n; k++) cherche(d.l[k], 1)->tolere = 1; continue; }
        if (!strcmp(t, ".SILENT")) { if (!d.n) opt_s = 1; for (int k = 0; k < d.n; k++) cherche(d.l[k], 1)->muet = 1; continue; }
        Cible *c = cherche(t, 1);
        c->declaree = 1;
        if (est_inference(t) && !d.n) c->deps.n = 0;
        for (int k = 0; k < d.n; k++) if (strcmp(d.l[k], ".WAIT")) pousse(&c->deps, d.l[k]);
        if (!premiere && !(*t == '.' && !strchr(t, '/')) ) premiere = c;
        if (nregle < 256) regle[nregle++] = c;
    }
    if (pv) commande(pv + 1);
    free(gauche); free(droite);
}
static void lit_makefile(const char *nom, int optionnel)
{
    FILE *f = !strcmp(nom, "-") ? stdin : fopen(nom, "r");
    if (!f) { if (optionnel) return; arret("impossible d'ouvrir %s", nom); }
    char *l = NULL;
    size_t cap = 0;
    ssize_t n;
    Texte t = { 0 };
    nregle = 0;
    while ((n = getline(&l, &cap, f)) >= 0) {
        if (n && l[n - 1] == '\n') l[--n] = 0;
        int recette = l[0] == '\t' && nregle;
        t.n = 0;
        ajoute(&t, recette ? l + 1 : l, n - recette);
        /* suites de lignes */
        for (;;) {
            size_t k = 0;
            while (k < t.n && t.p[t.n - 1 - k] == '\\') k++;
            if (!(k & 1) || (n = getline(&l, &cap, f)) < 0) break;
            if (n && l[n - 1] == '\n') l[--n] = 0;
            char *s = l;
            if (recette) { if (*s == '\t') s++; chaine(&t, "\n"); }
            else { t.p[--t.n] = 0; while (*s == ' ' || *s == '\t') s++; chaine(&t, " "); }
            chaine(&t, s);
        }
        if (recette) { commande(t.p); continue; }
        char *s = t.p;
        const char *diese = au_sommet(s, "#"), *pv = au_sommet(s, ";"), *deux = au_sommet(s, ":");
        /* apres ";" d'une regle, "#" appartient a la commande */
        if (diese && !(pv && deux && deux < pv && pv < diese)) s[diese - s] = 0;
        while (*s == ' ' || *s == '\t') s++;
        if (!*s) continue;
        int incl = !strncmp(s, "include ", 8) ? 8 : !strncmp(s, "-include ", 9) ? 9 : 0;
        if (incl) {
            Liste g = { 0 };
            mots(etendu(s + incl, NULL), &g);
            for (int i = 0; i < g.n; i++) lit_makefile(g.l[i], incl == 9);
            nregle = 0;
            continue;
        }
        char *egal = (char *)au_sommet(s, "=");
        deux = au_sommet(s, ":");
        const char *apres = deux;
        while (apres && *apres == ':') apres++;
        if (egal && (!deux || egal < deux || (apres && *apres == '=' && apres == egal))) { definition(s, egal, O_FICHIER); nregle = 0; }
        else if (deux) ligne_regle(s, deux);
        else {
            char *x = etendu(s, NULL);
            while (isspace((unsigned char)*x)) x++;
            if (*x) arret("ligne incomprise : %s", s);
        }
    }
    free(l); free(t.p);
    nregle = 0;
    if (f != stdin) fclose(f);
}

/* ---------- mise a jour ---------- */
/* date d'un fichier ou d'un membre d'archive lib(m) ; -1 s'il n'existe pas */
static long date_de(const char *n)
{
    const char *par = strchr(n, '(');
    if (par && n[strlen(n) - 1] == ')') {
        char *lib = copie(n, par - n), *m = copie(par + 1, strlen(par) - 2);
        size_t t;
        unsigned char *d = lit_tout(lib, &t);
        long r = -1;
        Archive a = { 0 };
        if (d && ar_decode(d, t, &a) > 0)
            for (int i = 0; i < a.n; i++) { if (!strcmp(a.m[i].nom, m)) r = a.m[i].date; }
        for (int i = 0; i < a.n; i++) { free(a.m[i].nom); free(a.m[i].d); }
        free(a.m); free(d); free(lib); free(m);
        return r;
    }
    struct stat st;
    return stat(n, &st) ? -1 : (long)st.st_mtime;
}
static const char *en_cours;        /* cible a effacer si l'on est interrompu */
static void interrompu(int s)
{
    if (en_cours && !opt_n && !opt_q && !opt_p) { struct stat st; if (!stat(en_cours, &st) && !S_ISDIR(st.st_mode)) unlink(en_cours); }
    signal(s, SIG_DFL);
    raise(s);
}
static int lance(const char *cmd, int tolere)
{
    fflush(stdout);
    pid_t p = fork();
    if (p < 0) arret("%s", "fork impossible");
    if (!p) {
        Texte sh = { 0 };
        ajoute(&sh, "", 0);
        valeur_de("SHELL", NULL, &sh, 0);
        execl(sh.p, "sh", tolere ? "-c" : "-ec", cmd, (char *)NULL);
        _exit(127);
    }
    int e;
    while (waitpid(p, &e, 0) < 0) if (errno != EINTR) return 1;
    return WIFEXITED(e) ? WEXITSTATUS(e) : 128 + WTERMSIG(e);
}
static int commandes_lancees, perime_vu;
static int execute(Cible *c, const Liste *cmds, const Contexte *x)
{
    for (int i = 0; i < cmds->n; i++) {
        const char *s = cmds->l[i];
        int muet = opt_s || c->muet, tolere = opt_i || c->tolere, force = 0;
        int recursif = strstr(s, "$(MAKE)") || strstr(s, "${MAKE}");
        char *e = etendu(s, x), *d = e;
        for (;; d++) {
            if (*d == '@') muet = 1;
            else if (*d == '-') tolere = 1;
            else if (*d == '+') force = 1;
            else if (*d != ' ' && *d != '\t') break;
        }
        force |= recursif;
        if (!*d) { free(e); continue; }
        commandes_lancees++;
        if (opt_q && !force) { perime_vu = 1; free(e); continue; }
        if (opt_t && !force) { free(e); continue; }
        if (opt_n || !muet) puts(d);
        if (opt_n && !force) { free(e); continue; }
        int r = lance(d, tolere);
        free(e);
        if (r) {
            if (tolere) { fprintf(stderr, "make: %s : erreur %d (ignoree)\n", c->nom, r); continue; }
            fprintf(stderr, "make: %s : erreur %d\n", c->nom, r);
            return 1;
        }
    }
    return 0;
}
/* cherche une regle d'inference ; rend ses commandes et remplit source et radical */
static const Liste *inference(const char *nom, char **source, char **radical)
{
    size_t n = strlen(nom);
    const char *par = strchr(nom, '(');
    for (int i = -1; i < suffixes.n; i++) {
        const char *s2 = "";
        size_t base = n;
        if (par && nom[n - 1] == ')') {                 /* lib(m.o) : regle .s1.a */
            if (i != -1) return NULL;
            s2 = ".a";
            const char *point = strrchr(par, '.');
            base = point ? (size_t)(point - par - 1) : strlen(par) - 2;
        } else if (i >= 0) {
            s2 = suffixes.l[i];
            size_t l = strlen(s2);
            if (l >= n || strcmp(nom + n - l, s2)) continue;
            base = n - l;
        } else continue;
        char *rad = par ? copie(par + 1, base) : copie(nom, base);
        for (int k = 0; k < suffixes.n; k++) {
            char r[128], src[1024];
            snprintf(r, sizeof r, "%s%s", suffixes.l[k], s2);
            Cible *c = cherche(r, 0);
            if (!c || !c->cmds.n) continue;
            snprintf(src, sizeof src, "%s%s", rad, suffixes.l[k]);
            if (date_de(src) >= 0 || cherche(src, 0)) { *source = dup_(src); *radical = rad; return &c->cmds; }
        }
        free(rad);
    }
    /* suffixe unique : "prog" depuis "prog.c" */
    int connu = 0;
    for (int i = 0; i < suffixes.n; i++) { size_t l = strlen(suffixes.l[i]); if (l < n && !strcmp(nom + n - l, suffixes.l[i])) connu = 1; }
    if (!connu && !par) for (int k = 0; k < suffixes.n; k++) {
        Cible *c = cherche(suffixes.l[k], 0);
        char src[1024];
        if (!c || !c->cmds.n) continue;
        snprintf(src, sizeof src, "%s%s", nom, suffixes.l[k]);
        if (date_de(src) >= 0) { *source = dup_(src); *radical = dup_(nom); return &c->cmds; }
    }
    return NULL;
}
/* 0 si tout va bien */
static int mets_a_jour(const char *nom, const char *demandeur)
{
    Cible *c = cherche(nom, 1);
    if (c->etat == 2) return 0;
    if (c->etat == 3) return 1;
    if (c->etat == 1) { fprintf(stderr, "make: dependance circulaire ignoree : %s <- %s\n", demandeur, nom); return 0; }
    c->etat = 1;
    const Liste *cmds = &c->cmds;
    char *source = NULL, *radical = NULL;
    Liste deps = { 0 };
    int infere = 0;
    if (!c->cmds.n && !c->factice) {
        const Liste *r = inference(nom, &source, &radical);
        if (r) { cmds = r; pousse(&deps, source); infere = 1; }
    }
    for (int i = 0; i < c->deps.n; i++) if (!infere || strcmp(c->deps.l[i], source)) pousse(&deps, c->deps.l[i]);
    if (!cmds->n && !c->deps.n && !c->factice && date_de(nom) < 0 && !contient(&suffixes, nom)) {
        Cible *d = cherche(".DEFAULT", 0);
        if (d && d->cmds.n) { cmds = &d->cmds; source = dup_(nom); }
        else if (!c->declaree) {
            fprintf(stderr, demandeur ? "make: aucune regle pour %s, demande par %s\n" : "make: aucune regle pour %s\n", nom, demandeur);
            c->etat = 3;
            if (!opt_k) exit(2);
            return 1;
        }
    }
    int rate = 0;
    for (int i = 0; i < deps.n; i++) {
        if (mets_a_jour(deps.l[i], nom)) rate = 1;
        if (rate && !opt_k) break;
    }
    if (rate) { fprintf(stderr, "make: %s n'est pas refait a cause d'erreurs\n", nom); c->etat = 3; return 1; }
    long date = c->factice ? -1 : date_de(nom);
    Liste recentes = { 0 };
    int perime = date < 0;
    for (int i = 0; i < deps.n; i++) {
        Cible *d = cherche(deps.l[i], 0);
        long dd = d && d->factice ? -1 : date_de(deps.l[i]);
        if (date < 0 || dd > date || (d && d->refait && dd < 0) || (d && d->refait && (opt_n || opt_q || opt_t))) { perime = 1; pousse(&recentes, deps.l[i]); }
    }
    if (perime) {
        const char *par = strchr(nom, '(');
        char *lib = NULL, *membre = NULL;
        if (par && nom[strlen(nom) - 1] == ')') { lib = copie(nom, par - nom); membre = copie(par + 1, strlen(par) - 2); }
        char *rad = radical;
        if (!rad) {                                     /* $* d'une regle ordinaire : sans le suffixe */
            const char *point = strrchr(nom, '.');
            rad = point && contient(&suffixes, point) ? copie(nom, point - nom) : dup_(nom);
        }
        Contexte x = { lib ? lib : nom, membre, source ? source : deps.n ? deps.l[0] : NULL, rad, &deps, &recentes };
        int avant = commandes_lancees;
        en_cours = c->precieux || c->factice || lib ? NULL : nom;
        if (execute(c, cmds, &x)) {
            if (en_cours && date_de(nom) != date && !c->precieux) unlink(nom);
            en_cours = NULL;
            c->etat = 3;
            if (!opt_k) exit(2);
            return 1;
        }
        en_cours = NULL;
        if (cmds->n || recentes.n || date < 0) c->refait = 1;
        if (opt_t && commandes_lancees > avant && !c->factice && !lib) {
            if (!opt_s) printf("touch %s\n", nom);
            if (!opt_n && !opt_q) { int f = open(nom, O_WRONLY | O_CREAT, 0666); if (f >= 0) close(f); utime(nom, NULL); }
        }
    }
    c->etat = 2;
    return 0;
}

/* ---------- regles et macros d'origine ---------- */
static const char *integrees[][2] = {
    { ".c", "$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $<" },
    { ".sh", "cp $< $@\nchmod a+x $@" },
    { ".c.o", "$(CC) $(CFLAGS) -c $<" },
    { ".y.o", "$(YACC) $(YFLAGS) $<\n$(CC) $(CFLAGS) -c y.tab.c\nrm -f y.tab.c\nmv y.tab.o $@" },
    { ".l.o", "$(LEX) $(LFLAGS) $<\n$(CC) $(CFLAGS) -c lex.yy.c\nrm -f lex.yy.c\nmv lex.yy.o $@" },
    { ".y.c", "$(YACC) $(YFLAGS) $<\nmv y.tab.c $@" },
    { ".l.c", "$(LEX) $(LFLAGS) $<\nmv lex.yy.c $@" },
    { ".c.a", "$(CC) -c $(CFLAGS) $<\n$(AR) $(ARFLAGS) $@ $*.o\nrm -f $*.o" },
};
static void regles_integrees(void)
{
    static const char *s[] = { ".o", ".c", ".y", ".l", ".a", ".sh" };
    for (int i = 0; i < 6; i++) pousse(&suffixes, s[i]);
    for (unsigned i = 0; i < sizeof integrees / sizeof *integrees; i++) {
        Cible *c = cherche(integrees[i][0], 1);
        char *t = dup_(integrees[i][1]);
        for (char *l = strtok(t, "\n"); l; l = strtok(NULL, "\n")) pousse(&c->cmds, l);
        free(t);
    }
}
static void affiche(void)
{
    for (Macro *m = macros; m; m = m->s) printf("%s %s %s\n", m->nom, m->immediate ? "::=" : "=", m->valeur);
    printf("\n.SUFFIXES:");
    for (int i = 0; i < suffixes.n; i++) printf(" %s", suffixes.l[i]);
    printf("\n");
    for (Cible *c = cibles; c; c = c->s) {
        printf("\n%s:", c->nom);
        for (int i = 0; i < c->deps.n; i++) printf(" %s", c->deps.l[i]);
        printf("\n");
        for (int i = 0; i < c->cmds.n; i++) printf("\t%s\n", c->cmds.l[i]);
    }
}
static void usage(void) { fputs("usage: make [-einpqrst] [-f makefile] ... [-j n] [-k|-S] [macro=valeur ...] [cible ...]\n", stderr); exit(2); }
static void option(int o)
{
    switch (o) {
    case 'e': opt_e = 1; break; case 'i': opt_i = 1; break; case 'k': opt_k = 1; break; case 'S': opt_k = 0; break;
    case 'n': opt_n = 1; break; case 'p': opt_p = 1; break; case 'q': opt_q = 1; break; case 'r': opt_r = 1; break;
    case 's': opt_s = 1; break; case 't': opt_t = 1; break;
    default: usage();
    }
}
extern char **environ;
int main(int ac, char **av)
{
    Liste fichiers = { 0 }, buts = { 0 }, defs = { 0 }, env_defs = { 0 };
    /* MAKEFLAGS d'abord : des lettres, puis des definitions */
    const char *mf = getenv("MAKEFLAGS");
    if (mf) {
        Liste l = { 0 };
        mots(mf, &l);
        for (int i = 0; i < l.n; i++) {
            if (strchr(l.l[i], '=')) pousse(&env_defs, l.l[i]);
            else for (const char *p = l.l[i] + (*l.l[i] == '-'); *p; p++) if (strchr("eiknqrstS", *p)) option(*p);
        }
    }
    int fin_options = 0;
    for (int i = 1; i < ac; i++) {
        char *a = av[i];
        if (!fin_options && !strcmp(a, "--")) { fin_options = 1; continue; }
        if (!fin_options && a[0] == '-' && a[1]) {
            for (const char *p = a + 1; *p; p++) {
                if (*p == 'f' || *p == 'j') {
                    const char *v = p[1] ? p + 1 : ++i < ac ? av[i] : NULL;
                    if (!v) usage();
                    if (*p == 'f') pousse(&fichiers, v);
                    break;
                }
                option(*p);
            }
        } else if (strchr(a, '=')) pousse(&defs, a);
        else pousse(&buts, a);
    }
    for (char **e = environ; *e; e++) {
        char *x = dup_(*e), *eg = strchr(x, '=');
        if (!eg) continue;
        *eg = 0;
        if (strcmp(x, "SHELL") && strcmp(x, "MAKEFLAGS")) pose(x, eg + 1, 1, opt_e ? O_ENV_FORT : O_ENV);
        free(x);
    }
    pose("SHELL", "/bin/sh", 0, O_INTERNE);
    pose("MAKE", av[0], 0, O_INTERNE);
    pose("AR", "ar", 0, O_INTERNE);
    pose("YACC", "yacc", 0, O_INTERNE);
    pose("LEX", "lex", 0, O_INTERNE);
    pose("CC", "c17", 0, O_INTERNE);
    if (!opt_r) {
        pose("ARFLAGS", "-rv", 0, O_INTERNE); pose("CFLAGS", "-O 1", 0, O_INTERNE); pose("LDFLAGS", "", 0, O_INTERNE);
        pose("YFLAGS", "", 0, O_INTERNE); pose("LFLAGS", "", 0, O_INTERNE);
        regles_integrees();
    }
    for (int i = 0; i < env_defs.n; i++) { char *x = dup_(env_defs.l[i]); definition(x, strchr(x, '='), O_MAKEFLAGS); }
    for (int i = 0; i < defs.n; i++) { char *x = dup_(defs.l[i]); definition(x, strchr(x, '='), O_COMMANDE); }
    /* les options et les definitions passent aux make fils */
    Texte t = { 0 };
    ajoute(&t, "-", 1);
    const char *lettres = "eiknpqrst";
    int drapeaux[] = { opt_e, opt_i, opt_k, opt_n, 0, opt_q, opt_r, opt_s, opt_t };
    for (int i = 0; i < 9; i++) if (drapeaux[i]) ajoute(&t, lettres + i, 1);
    if (t.n == 1) t.n = 0, t.p[0] = 0;
    for (int i = 0; i < env_defs.n + defs.n; i++) {
        const char *d = i < env_defs.n ? env_defs.l[i] : defs.l[i - env_defs.n];
        if (t.n) chaine(&t, " ");
        for (; *d; d++) { if (*d == ' ' || *d == '\t' || *d == '\\') chaine(&t, "\\"); ajoute(&t, d, 1); }
    }
    setenv("MAKEFLAGS", t.p, 1);
    for (Macro *m = macros; m; m = m->s) if (m->origine == O_COMMANDE && strcmp(m->nom, "SHELL")) setenv(m->nom, m->valeur, 1);

    if (!fichiers.n) {
        if (date_de("makefile") >= 0) pousse(&fichiers, "makefile");
        else if (date_de("Makefile") >= 0) pousse(&fichiers, "Makefile");
    }
    for (int i = 0; i < fichiers.n; i++) lit_makefile(fichiers.l[i], 0);
    if (opt_p) affiche();
    if (!buts.n) {
        if (premiere) pousse(&buts, premiere->nom);
        else if (opt_p) return 0;
        else arret("%s", "aucune cible");
    }
    signal(SIGINT, interrompu); signal(SIGTERM, interrompu); signal(SIGHUP, interrompu); signal(SIGQUIT, interrompu);
    int statut = 0;
    for (int i = 0; i < buts.n; i++) {
        int avant = commandes_lancees;
        if (mets_a_jour(buts.l[i], NULL)) statut = 2;
        else if (commandes_lancees == avant && !opt_q && !opt_s) printf("make: '%s' est a jour\n", buts.l[i]);
        if (statut && !opt_k) break;
    }
    fflush(stdout);
    return statut ? statut : perime_vu;
}
