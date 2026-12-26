/* messages traduits : fichiers .mo, disposition GNU */
#include <libc.h>
#include <locale.h>
#include <libintl.h>

#define DOSSIER "/usr/share/locale"
static char domaine[NAME_MAX + 1] = "messages";
static struct liaison { struct liaison *suiv; char *dom, *dossier, *codes; } *liaisons;
static struct catalogue {
    struct catalogue *suiv; char *chemin, *d; size_t taille; unsigned n, orig, trad; char *pluriel; unsigned long npl;
} *catalogues;

static struct liaison *liaison_de(const char *dom, int cree)
{
    for (struct liaison *l = liaisons; l; l = l->suiv) if (!strcmp(l->dom, dom)) return l;
    if (!cree) return NULL;
    struct liaison *l = calloc(1, sizeof *l);
    if (!l || !(l->dom = strdup(dom))) return NULL;
    l->suiv = liaisons; liaisons = l;
    return l;
}
char *textdomain(const char *d)
{
    if (d) snprintf(domaine, sizeof domaine, "%s", *d ? d : "messages");
    return domaine;
}
char *bindtextdomain(const char *dom, const char *dossier)
{
    static char defaut[] = DOSSIER;
    if (!dom || !*dom) return NULL;
    struct liaison *l = liaison_de(dom, dossier != NULL);
    if (dossier && l) l->dossier = strdup(dossier);       /* les anciens pointeurs restent valables */
    return l && l->dossier ? l->dossier : defaut;
}
char *bind_textdomain_codeset(const char *dom, const char *codes)
{
    if (!dom || !*dom) return NULL;
    struct liaison *l = liaison_de(dom, codes != NULL);
    if (codes && l) l->codes = strdup(codes);             /* aucune conversion : memorise seulement */
    return l ? l->codes : NULL;
}

static unsigned long mot(const struct catalogue *c, size_t o)
{
    const unsigned char *p = (const unsigned char *)c->d + o;
    return o + 4 <= c->taille ? p[0] | p[1] << 8 | p[2] << 16 | (unsigned long)p[3] << 24 : 0;
}
/* chaine i de la table : terminee par un zero et entierement dans le fichier */
static const char *chaine(const struct catalogue *c, unsigned table, unsigned i, size_t *l)
{
    size_t n = mot(c, table + 8 * (size_t)i), o = mot(c, table + 8 * (size_t)i + 4);
    if (o >= c->taille || n >= c->taille - o || c->d[o + n]) return NULL;
    if (l) *l = n;
    return c->d + o;
}
static const char *cherche(const struct catalogue *c, const char *id, size_t *l)
{
    unsigned bas = 0, haut = c->n;
    while (bas < haut) {
        unsigned m = bas + (haut - bas) / 2;
        const char *o = chaine(c, c->orig, m, NULL);
        if (!o) return NULL;
        int r = strcmp(id, o);
        if (!r) return chaine(c, c->trad, m, l);
        if (r < 0) haut = m; else bas = m + 1;
    }
    return NULL;
}
static struct catalogue *charge(const char *chemin)
{
    for (struct catalogue *c = catalogues; c; c = c->suiv) if (!strcmp(c->chemin, chemin)) return c;
    struct stat s;
    int f = open(chemin, O_RDONLY);
    if (f < 0) return NULL;
    struct catalogue *c = calloc(1, sizeof *c);
    if (!c || fstat(f, &s) || s.st_size < 20 || s.st_size > 1 << 24 || !(c->d = malloc(s.st_size))) goto rate;
    for (c->taille = 0; c->taille < (size_t)s.st_size;) {
        ssize_t n = read(f, c->d + c->taille, s.st_size - c->taille);
        if (n <= 0) goto rate;
        c->taille += n;
    }
    if (mot(c, 0) != 0x950412de) goto rate;
    c->n = mot(c, 8); c->orig = mot(c, 12); c->trad = mot(c, 16);
    if (c->n > c->taille / 16 || !(c->chemin = strdup(chemin))) goto rate;
    close(f);
    c->npl = 2;
    const char *entete = cherche(c, "", NULL), *p = entete ? strstr(entete, "Plural-Forms:") : NULL;
    if (p) {
        const char *np = strstr(p, "nplurals="), *e = strstr(p, "plural=");
        if (np) c->npl = strtoul(np + 9, NULL, 10);
        if (e) {
            size_t n = strcspn(e + 7, ";\n");
            if ((c->pluriel = malloc(n + 1))) memcpy(c->pluriel, e + 7, n), c->pluriel[n] = 0;
        }
    }
    c->suiv = catalogues; catalogues = c;
    return c;
rate:
    if (c) free(c->d), free(c);
    close(f);
    return NULL;
}

/* expression C de l'en-tete Plural-Forms, sur la variable n */
struct expr { const char *p; unsigned long n; int prof, faux; };
static unsigned long ternaire(struct expr *e);
static void blancs(struct expr *e) { while (*e->p == ' ' || *e->p == '\t') e->p++; }
static unsigned long primaire(struct expr *e)
{
    blancs(e);
    if (e->faux || ++e->prof > 100) { e->faux = 1; return 0; }
    unsigned long v = 0;
    if (*e->p == '!') { e->p++; v = !primaire(e); }
    else if (*e->p == '(') { e->p++; v = ternaire(e); blancs(e); if (*e->p == ')') e->p++; else e->faux = 1; }
    else if (*e->p == 'n') { e->p++; v = e->n; }
    else if (*e->p >= '0' && *e->p <= '9') while (*e->p >= '0' && *e->p <= '9') v = v * 10 + *e->p++ - '0';
    else e->faux = 1;
    e->prof--;
    return v;
}
static unsigned long binaire(struct expr *e, int niveau)
{
    static const char *const ops[][5] = { { "||" }, { "&&" }, { "==", "!=" }, { "<=", ">=", "<", ">" }, { "+", "-" }, { "*", "/", "%" } };
    if (niveau == 6) return primaire(e);
    unsigned long a = binaire(e, niveau + 1);
    for (;;) {
        blancs(e);
        const char *o = NULL;
        for (int k = 0; k < 5 && ops[niveau][k]; k++)
            if (!strncmp(e->p, ops[niveau][k], strlen(ops[niveau][k]))) { o = ops[niveau][k]; break; }
        if (!o || e->faux) return a;
        e->p += strlen(o);
        unsigned long b = binaire(e, niveau + 1);
        switch (*o) {
        case '|': a = a || b; break;
        case '&': a = a && b; break;
        case '=': a = a == b; break;
        case '!': a = a != b; break;
        case '<': a = o[1] ? a <= b : a < b; break;
        case '>': a = o[1] ? a >= b : a > b; break;
        case '+': a += b; break;
        case '-': a -= b; break;
        case '*': a *= b; break;
        default: if (!b) e->faux = 1; else a = *o == '/' ? a / b : a % b;
        }
    }
}
static unsigned long ternaire(struct expr *e)
{
    if (++e->prof > 100) { e->faux = 1; return 0; }
    unsigned long c = binaire(e, 0), r = c;
    blancs(e);
    if (*e->p == '?' && !e->faux) {
        e->p++;
        unsigned long a = ternaire(e); blancs(e);
        if (*e->p != ':') { e->faux = 1; return 0; }
        e->p++;
        unsigned long b = ternaire(e);
        r = c ? a : b;
    }
    e->prof--;
    return r;
}
static unsigned long indice(const struct catalogue *c, unsigned long n)
{
    if (c->pluriel) {
        struct expr e = { c->pluriel, n };
        unsigned long v = ternaire(&e);
        if (!e.faux && v < c->npl) return v;
    }
    return n != 1;
}

static const char *variable(const char *nom) { const char *v = getenv(nom); return v && *v ? v : NULL; }
static struct catalogue *trouve(const char *dom, int categorie)
{
    const char *cat = categorie == LC_CTYPE ? "LC_CTYPE" : categorie == LC_NUMERIC ? "LC_NUMERIC" : categorie == LC_TIME ? "LC_TIME" :
                      categorie == LC_COLLATE ? "LC_COLLATE" : categorie == LC_MONETARY ? "LC_MONETARY" : "LC_MESSAGES";
    /* le nom vient de l'environnement : setlocale ne connait ici que C et POSIX */
    const char *loc = variable("LC_ALL");
    if (!loc) loc = variable(cat);
    if (!loc) loc = variable("LANG");
    if (!loc || !strcmp(loc, "C") || !strcmp(loc, "POSIX")) return NULL;
    const char *liste = variable("LANGUAGE");
    if (!liste) liste = loc;
    struct liaison *l = liaison_de(dom, 0);
    const char *dossier = l && l->dossier ? l->dossier : DOSSIER;
    while (*liste) {
        size_t n = strcspn(liste, ":");
        char nom[64];
        if (n && n < sizeof nom) {
            memcpy(nom, liste, n); nom[n] = 0;
            /* fr_FR.UTF-8, puis fr_FR, puis fr */
            for (int k = 0; k < 3 && !strchr(nom, '/'); k++) {
                char chemin[PATH_MAX];
                if (snprintf(chemin, sizeof chemin, "%s/%s/%s/%s.mo", dossier, nom, cat, dom) < (int)sizeof chemin) {
                    struct catalogue *c = charge(chemin);
                    if (c) return c;
                }
                char *x = k ? strchr(nom, '_') : strpbrk(nom, ".@");
                if (x) *x = 0;
            }
        }
        liste += n + (liste[n] == ':');
    }
    return NULL;
}
char *dcngettext(const char *dom, const char *id, const char *id2, unsigned long n, int categorie)
{
    int e = errno;
    char *repli = (char *)(id2 && n != 1 ? id2 : id);
    if (!id) return NULL;
    struct catalogue *c = trouve(dom && *dom ? dom : domaine, categorie);
    size_t l = 0; const char *t = c && *id ? cherche(c, id, &l) : NULL;
    errno = e;
    if (!t) return repli;
    if (!id2) return (char *)t;
    const char *fin = t + l;
    for (unsigned long i = indice(c, n); i && t < fin; i--) t += strlen(t) + 1;
    return t < fin ? (char *)t : repli;
}
char *dcgettext(const char *d, const char *id, int c) { return dcngettext(d, id, NULL, 1, c); }
char *dgettext(const char *d, const char *id) { return dcngettext(d, id, NULL, 1, LC_MESSAGES); }
char *gettext(const char *id) { return dcngettext(NULL, id, NULL, 1, LC_MESSAGES); }
char *ngettext(const char *id, const char *id2, unsigned long n) { return dcngettext(NULL, id, id2, n, LC_MESSAGES); }
char *dngettext(const char *d, const char *id, const char *id2, unsigned long n) { return dcngettext(d, id, id2, n, LC_MESSAGES); }
