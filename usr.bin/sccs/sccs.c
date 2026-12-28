/* admin get delta unget sact prs rmdel val sccs : garder les versions successives d'un fichier.
   Format propre a ce systeme : chaque version garde son texte entier.
       @SCCS
       @d sid jour heure auteur
       @c ligne de commentaire
       @t                        puis le texte, chaque ligne precedee d'un espace
   Les versions sont rangees de la plus ancienne a la plus recente, sans branches. */
#include "libc.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <pwd.h>

struct version { char sid[24], jour[16], heure[16], auteur[40], *comment, *texte; size_t taille; };
static struct version v[256];
static int nv;
static const char *moi = "sccs";

static int faux(const char *quoi, const char *pourquoi) { fprintf(stderr, "%s : %s : %s\n", moi, quoi, pourquoi); return 1; }
static const char *utilisateur(void) { struct passwd *p = getpwuid(getuid()); return p ? p->pw_name : "?"; }
static void colle(char **d, size_t *n, const char *s, size_t l)
{
    if (!(*d = realloc(*d, *n + l + 1))) exit(2);
    memcpy(*d + *n, s, l);
    (*d)[*n += l] = 0;
}
static char *lit_flux(FILE *f, size_t *n)
{
    char *d = NULL, bloc[1024];
    size_t l;
    *n = 0;
    colle(&d, n, "", 0);
    while ((l = fread(bloc, 1, sizeof bloc, f))) colle(&d, n, bloc, l);
    return d;
}
/* dir/s.nom -> dir/p.nom, ou nom si lettre vaut 0 (dans le repertoire courant) */
static int voisin(const char *s, char lettre, char *d, size_t taille)
{
    const char *base = strrchr(s, '/');
    base = base ? base + 1 : s;
    if (strncmp(base, "s.", 2) || !base[2]) return 0;
    if (!lettre) snprintf(d, taille, "%s", base + 2);
    else snprintf(d, taille, "%.*s%c.%s", (int)(base - s), s, lettre, base + 2);
    return 1;
}
static int charge(const char *s)
{
    FILE *f = fopen(s, "r");
    if (!f) return faux(s, strerror(errno));
    size_t n, nc = 0;
    char *t = lit_flux(f, &n), *p = t;
    fclose(f);
    nv = 0;
    if (strncmp(p, "@SCCS\n", 6)) return faux(s, "ce n'est pas un fichier SCCS");
    for (p += 6; *p; ) {
        char *fin = strchr(p, '\n');
        if (!fin) return faux(s, "fichier abime");
        *fin = 0;
        struct version *x = nv ? &v[nv - 1] : NULL;
        if (*p == ' ' && x) { colle(&x->texte, &x->taille, p + 1, strlen(p + 1)); colle(&x->texte, &x->taille, "\n", 1); }
        else if (!strncmp(p, "@d ", 3) && nv < 256) {
            x = &v[nv++];
            memset(x, 0, sizeof *x);
            if (sscanf(p + 3, "%23s %15s %15s %39s", x->sid, x->jour, x->heure, x->auteur) != 4) return faux(s, "fichier abime");
            nc = 0;
            colle(&x->comment, &nc, "", 0);
            colle(&x->texte, &x->taille, "", 0);
        } else if (!strncmp(p, "@c ", 3) && x) { colle(&x->comment, &nc, p + 3, strlen(p + 3)); colle(&x->comment, &nc, "\n", 1); }
        else if (!strcmp(p, "@n") && x && x->taille) x->texte[--x->taille] = 0;   /* pas de saut de ligne final */
        else if (strcmp(p, "@t") || !x) return faux(s, "fichier abime");
        p = fin + 1;
    }
    free(t);
    return nv ? 0 : faux(s, "aucune version");
}
static int enregistre(const char *s)
{
    char x[PATH_MAX];
    if (!voisin(s, 'x', x, sizeof x)) return faux(s, "le nom doit commencer par s.");
    FILE *f = fopen(x, "w");
    if (!f) return faux(x, strerror(errno));
    fputs("@SCCS\n", f);
    for (int i = 0; i < nv; i++) {
        fprintf(f, "@d %s %s %s %s\n", v[i].sid, v[i].jour, v[i].heure, v[i].auteur);
        for (const char *p = v[i].comment; *p; ) {
            size_t l = strcspn(p, "\n");
            fprintf(f, "@c %.*s\n", (int)l, p);
            p += l + (p[l] == '\n');
        }
        fputs("@t\n", f);
        int coupe = 0;
        for (size_t k = 0; k < v[i].taille; ) {
            const char *p = v[i].texte + k, *fin = memchr(p, '\n', v[i].taille - k);
            size_t l = fin ? (size_t)(fin - p) : v[i].taille - k;
            fprintf(f, " %.*s\n", (int)l, p);
            coupe = !fin;
            k += l + 1;
        }
        if (coupe) fputs("@n\n", f);
    }
    if (fclose(f) || chmod(x, 0444) || rename(x, s)) return faux(s, strerror(errno));
    return 0;
}
static void date_du_jour(struct version *x)
{
    time_t t = time(NULL);
    struct tm *m = localtime(&t);
    strftime(x->jour, sizeof x->jour, "%y/%m/%d", m);
    strftime(x->heure, sizeof x->heure, "%H:%M:%S", m);
    snprintf(x->auteur, sizeof x->auteur, "%s", utilisateur());
}
/* la version demandee : "R.L", ou "R" pour la derniere de la version R ; rien : la derniere */
static int cherche(const char *sid)
{
    for (int i = nv - 1; i >= 0; i--) {
        size_t l = sid ? strlen(sid) : 0;
        if (!sid || !strcmp(v[i].sid, sid) || (!strchr(sid, '.') && !strncmp(v[i].sid, sid, l) && v[i].sid[l] == '.')) return i;
    }
    return -1;
}
static void suivant(const char *sid, const char *release, char *d, size_t taille)
{
    unsigned r = 1, l = 1;
    sscanf(sid, "%u.%u", &r, &l);
    if (release && strtoul(release, NULL, 10) > r) snprintf(d, taille, "%lu.1", strtoul(release, NULL, 10));
    else snprintf(d, taille, "%u.%u", r, l + 1);
}
/* ecrit le texte en remplacant les mots-cles %I% %M% %D% %T% %R% %L% %Z% %W% */
static void developpe(FILE *s, const struct version *x, const char *module)
{
    for (size_t k = 0; k < x->taille; k++) {
        const char *p = x->texte + k;
        if (p[0] == '%' && k + 2 < x->taille && p[2] == '%' && strchr("IMDTRLZW", p[1]) && p[1]) {
            unsigned r = 0, l = 0;
            sscanf(x->sid, "%u.%u", &r, &l);
            if (p[1] == 'I') fputs(x->sid, s);
            else if (p[1] == 'M') fputs(module, s);
            else if (p[1] == 'D') fputs(x->jour, s);
            else if (p[1] == 'T') fputs(x->heure, s);
            else if (p[1] == 'R') fprintf(s, "%u", r);
            else if (p[1] == 'L') fprintf(s, "%u", l);
            else if (p[1] == 'Z') fputs("@(#)", s);
            else fprintf(s, "@(#)%s\t%s", module, x->sid);
            k += 2;
        } else putc(*p, s);
    }
}
/* les reservations (p.) : ancienne nouvelle auteur jour heure */
struct reserve { char vieux[24], neuf[24], qui[40], jour[16], heure[16]; };
static int reservations(const char *s, struct reserve *r)
{
    char p[PATH_MAX];
    voisin(s, 'p', p, sizeof p);
    FILE *f = fopen(p, "r");
    int n = 0;
    while (f && n < 32 && fscanf(f, "%23s %23s %39s %15s %15s", r[n].vieux, r[n].neuf, r[n].qui, r[n].jour, r[n].heure) == 5) n++;
    if (f) fclose(f);
    return n;
}
static int reserve_ecrit(const char *s, const struct reserve *r, int n, int sauf)
{
    char p[PATH_MAX];
    voisin(s, 'p', p, sizeof p);
    if (n - (sauf >= 0) == 0) { unlink(p); return 0; }
    FILE *f = fopen(p, "w");
    if (!f) return faux(p, strerror(errno));
    for (int i = 0; i < n; i++)
        if (i != sauf) fprintf(f, "%s %s %s %s %s\n", r[i].vieux, r[i].neuf, r[i].qui, r[i].jour, r[i].heure);
    return fclose(f) ? faux(p, strerror(errno)) : 0;
}
/* la reservation de l'utilisateur, eventuellement designee par -r ; -1 sinon */
static int la_mienne(const char *s, const struct reserve *r, int n, const char *sid)
{
    int trouve = -1, combien = 0;
    for (int i = 0; i < n; i++)
        if (!strcmp(r[i].qui, utilisateur()) && (!sid || !strcmp(sid, r[i].neuf) || !strcmp(sid, r[i].vieux))) trouve = i, combien++;
    if (combien == 1) return trouve;
    faux(s, combien ? "plusieurs reservations : preciser -r" : "rien de reserve a votre nom");
    return -1;
}

struct options { const char *r, *y, *i, *d; int n, e, k, p, s; };

static int fait_admin(const char *s, struct options *o)
{
    char x[PATH_MAX];
    if (!voisin(s, 'x', x, sizeof x)) return faux(s, "le nom doit commencer par s.");
    if (!o->n && !o->i) return faux(s, "seule la creation est prise en charge : -n ou -i");
    if (!access(s, F_OK)) return faux(s, "existe deja");
    memset(v, 0, sizeof *v);
    nv = 1;
    snprintf(v->sid, sizeof v->sid, "%s%s", o->r ? o->r : "1", o->r && strchr(o->r, '.') ? "" : ".1");
    date_du_jour(v);
    v->comment = strdup(o->y ? o->y : "creation");
    v->texte = strdup("");
    if (o->i) {
        FILE *f = *o->i ? fopen(o->i, "r") : stdin;
        if (!f) return faux(o->i, strerror(errno));
        v->texte = lit_flux(f, &v->taille);
    }
    return enregistre(s);
}
static int fait_get(const char *s, struct options *o)
{
    char g[PATH_MAX];
    if (!voisin(s, 0, g, sizeof g)) return faux(s, "le nom doit commencer par s.");
    if (charge(s)) return 1;
    int i = cherche(o->e && o->r && !strchr(o->r, '.') && strtoul(o->r, NULL, 10) > strtoul(v[nv - 1].sid, NULL, 10) ? NULL : o->r);
    if (i < 0) return faux(s, "version absente");
    struct reserve r[33];
    int n = 0;
    if (o->e) {
        n = reservations(s, r);
        for (int k = 0; k < n; k++)
            if (!strcmp(r[k].vieux, v[i].sid)) return faux(s, "cette version est deja reservee");
        if (i != nv - 1) return faux(s, "seule la derniere version se modifie (pas de branches)");
        struct stat st;
        if (!o->p && !stat(g, &st) && (st.st_mode & 0222)) return faux(g, "un fichier modifiable porte ce nom");
        struct version date;
        date_du_jour(&date);
        struct reserve *q = &r[n++];
        snprintf(q->vieux, sizeof q->vieux, "%s", v[i].sid);
        suivant(v[i].sid, o->r, q->neuf, sizeof q->neuf);
        snprintf(q->qui, sizeof q->qui, "%s", date.auteur);
        snprintf(q->jour, sizeof q->jour, "%s", date.jour);
        snprintf(q->heure, sizeof q->heure, "%s", date.heure);
    }
    FILE *f = stdout;
    if (!o->p) {
        unlink(g);
        if (!(f = fopen(g, "w"))) return faux(g, strerror(errno));
    }
    if (o->e || o->k) fwrite(v[i].texte, 1, v[i].taille, f);
    else developpe(f, &v[i], g);
    if (!o->p && (fclose(f) || chmod(g, o->e || o->k ? 0644 : 0444))) return faux(g, strerror(errno));
    if (o->e && reserve_ecrit(s, r, n, -1)) return 1;
    if (!o->s) {
        FILE *m = o->p ? stderr : stdout;
        fprintf(m, "%s\n", v[i].sid);
        if (o->e) fprintf(m, "nouvelle version %s\n", r[n - 1].neuf);
    }
    return 0;
}
static int fait_delta(const char *s, struct options *o)
{
    char g[PATH_MAX];
    if (!voisin(s, 0, g, sizeof g)) return faux(s, "le nom doit commencer par s.");
    if (charge(s)) return 1;
    struct reserve r[32];
    int n = reservations(s, r), k = la_mienne(s, r, n, o->r);
    if (k < 0) return 1;
    FILE *f = fopen(g, "r");
    if (!f) return faux(g, strerror(errno));
    if (nv == 256) return faux(s, "trop de versions");
    static char ligne[512];
    const char *y = o->y;
    if (!y) {
        fputs("commentaire ? ", stderr);
        y = fgets(ligne, sizeof ligne, stdin) ? ligne : "";
    }
    struct version *x = &v[nv++];
    memset(x, 0, sizeof *x);
    snprintf(x->sid, sizeof x->sid, "%s", r[k].neuf);
    date_du_jour(x);
    x->comment = strdup(y);
    x->texte = lit_flux(f, &x->taille);
    fclose(f);
    if (enregistre(s) || reserve_ecrit(s, r, n, k)) return 1;
    if (!o->n) unlink(g);
    if (!o->s) printf("%s\n", x->sid);
    return 0;
}
static int fait_unget(const char *s, struct options *o)
{
    char g[PATH_MAX];
    if (!voisin(s, 0, g, sizeof g)) return faux(s, "le nom doit commencer par s.");
    struct reserve r[32];
    int n = reservations(s, r), k = la_mienne(s, r, n, o->r);
    if (k < 0) return 1;
    if (reserve_ecrit(s, r, n, k)) return 1;
    if (!o->n) unlink(g);
    if (!o->s) printf("%s\n", r[k].neuf);
    return 0;
}
static int fait_sact(const char *s, struct options *o)
{
    (void)o;
    if (charge(s)) return 1;
    struct reserve r[32];
    int n = reservations(s, r);
    if (!n) fprintf(stderr, "%s : aucune reservation\n", s);
    for (int i = 0; i < n; i++) printf("%s %s %s %s %s\n", r[i].vieux, r[i].neuf, r[i].qui, r[i].jour, r[i].heure);
    return 0;
}
/* -d : :I: version, :D: date, :T: heure, :P: auteur, :C: commentaire, :M: module, :GB: texte */
static int fait_prs(const char *s, struct options *o)
{
    char g[PATH_MAX];
    if (!voisin(s, 0, g, sizeof g)) return faux(s, "le nom doit commencer par s.");
    if (charge(s)) return 1;
    int une = o->r ? cherche(o->r) : o->d ? nv - 1 : -1;
    if (o->r && une < 0) return faux(s, "version absente");
    for (int i = nv - 1; i >= 0; i--) {
        if (une >= 0 && i != une) continue;
        struct version *x = &v[i];
        if (!o->d) { printf("D %s %s %s %s\n%s%s", x->sid, x->jour, x->heure, x->auteur, x->comment, x->comment[strlen(x->comment) - 1] == '\n' ? "" : "\n"); continue; }
        for (const char *p = o->d; *p; p++) {
            if (!strncmp(p, ":I:", 3)) fputs(x->sid, stdout), p += 2;
            else if (!strncmp(p, ":D:", 3)) fputs(x->jour, stdout), p += 2;
            else if (!strncmp(p, ":T:", 3)) fputs(x->heure, stdout), p += 2;
            else if (!strncmp(p, ":P:", 3)) fputs(x->auteur, stdout), p += 2;
            else if (!strncmp(p, ":M:", 3)) fputs(g, stdout), p += 2;
            else if (!strncmp(p, ":C:", 3)) printf("%.*s", (int)strcspn(x->comment, "\n"), x->comment), p += 2;
            else if (!strncmp(p, ":GB:", 4)) fwrite(x->texte, 1, x->taille, stdout), p += 3;
            else if (*p == '\\' && p[1]) p++, putchar(*p == 'n' ? '\n' : *p == 't' ? '\t' : *p);
            else putchar(*p);
        }
        putchar('\n');
    }
    return 0;
}
static int fait_rmdel(const char *s, struct options *o)
{
    if (!o->r) return faux(s, "-r est obligatoire");
    if (charge(s)) return 1;
    if (strcmp(v[nv - 1].sid, o->r) || nv == 1) return faux(s, "seule la derniere version se retire, jamais la premiere");
    if (strcmp(v[nv - 1].auteur, utilisateur()) && getuid()) return faux(s, "cette version n'est pas la votre");
    struct reserve r[32];
    int n = reservations(s, r);
    for (int i = 0; i < n; i++)
        if (!strcmp(r[i].vieux, o->r)) return faux(s, "cette version est reservee");
    nv--;
    return enregistre(s);
}
static int fait_val(const char *s, struct options *o)
{
    if (charge(s)) return 1;
    if (o->r && cherche(o->r) < 0) return faux(s, "version absente");
    return 0;
}

static int lance(const char *nom, int argc, char **argv)
{
    static const struct { const char *nom, *options; int (*f)(const char *, struct options *); } t[] = {
        { "admin", "ni:r:y:", fait_admin }, { "get", "ekpsr:", fait_get }, { "delta", "nsr:y:", fait_delta },
        { "unget", "nsr:", fait_unget }, { "sact", "", fait_sact }, { "prs", "r:d:", fait_prs },
        { "rmdel", "r:", fait_rmdel }, { "val", "sr:", fait_val } };
    int c = 0;
    while (c < 8 && strcmp(nom, t[c].nom)) c++;
    if (c == 8) return -1;
    moi = t[c].nom;
    struct options o = { 0 };
    int k, statut = 0;
    optind = 1;
    while ((k = getopt(argc, argv, t[c].options)) != -1)
        switch (k) {
        case 'r': o.r = optarg; break;
        case 'y': o.y = optarg; break;
        case 'i': o.i = optarg; break;
        case 'd': o.d = optarg; break;
        case 'n': o.n = 1; break;
        case 'e': o.e = 1; break;
        case 'k': o.k = 1; break;
        case 'p': o.p = 1; break;
        case 's': o.s = 1; break;
        default: return 2;
        }
    if (optind == argc) { fprintf(stderr, "usage : %s [options] s.fichier...\n", moi); return 2; }
    for (; optind < argc; optind++) {
        /* prs, delta... chargent chaque fichier a leur tour */
        statut |= t[c].f(argv[optind], &o);
    }
    return statut;
}
int main(int argc, char **argv)
{
    const char *nom = strrchr(argv[0], '/');
    nom = nom ? nom + 1 : argv[0];
    int r = lance(nom, argc, argv);
    if (r >= 0) return r;
    /* sccs commande [options] fichier... : fichier designe SCCS/s.fichier */
    if (argc < 2) { fputs("usage : sccs commande [options] fichier...\n", stderr); return 2; }
    for (int i = 2; i < argc; i++) {
        if (argv[i][0] == '-' || !strncmp(argv[i], "s.", 2) || strstr(argv[i], "/s.")) continue;
        char *s = malloc(strlen(argv[i]) + 8);
        if (!s) return 2;
        sprintf(s, "SCCS/s.%s", argv[i]);
        if (!strcmp(argv[1], "admin") || !strcmp(argv[1], "create")) mkdir("SCCS", 0777);
        argv[i] = s;
    }
    r = lance(!strcmp(argv[1], "create") ? "admin" : argv[1], argc - 1, argv + 1);
    if (r < 0) { fprintf(stderr, "sccs : commande inconnue : %s\n", argv[1]); return 2; }
    return r;
}
