/* patch : applique des differences normales, unifiees, de contexte ou un script ed */
#include <libc.h>
#include <posix.h>
#include <unistd.h>
#include <sys/stat.h>

static void *mem(void *p, size_t n) { if (!(p = realloc(p, n ? n : 1))) { fputs("patch: memoire insuffisante\n", stderr); exit(2); } return p; }
typedef struct { char **l; int n, cap; int sans_fin; } Lignes;    /* lignes sans le saut final */
static void pousse(Lignes *a, const char *s)
{
    if (a->n == a->cap) a->l = mem(a->l, (a->cap = a->cap * 2 + 64) * sizeof *a->l);
    a->l[a->n++] = strcpy(mem(NULL, strlen(s) + 1), s);
}
static void insere(Lignes *a, int i, const char *s)
{
    pousse(a, "");
    char *x = a->l[a->n - 1];
    memmove(a->l + i + 1, a->l + i, (a->n - 1 - i) * sizeof *a->l);
    free(x);
    a->l[i] = strcpy(mem(NULL, strlen(s) + 1), s);
}
static void retire(Lignes *a, int i) { free(a->l[i]); memmove(a->l + i, a->l + i + 1, (--a->n - i) * sizeof *a->l); }
static int lit_lignes(FILE *f, Lignes *a)
{
    char *s = NULL;
    size_t cap = 0;
    ssize_t n;
    while ((n = getline(&s, &cap, f)) >= 0) {
        if (n && s[n - 1] == '\n') s[n - 1] = 0; else a->sans_fin = 1;
        pousse(a, s);
    }
    free(s);
    return ferror(f) ? -1 : 0;
}

/* un morceau : les lignes attendues a la ligne "debut" et leur remplacement.
   Chaque ligne porte son genre : ' ' contexte, '-' retiree, '+' ajoutee. */
typedef struct { Lignes l; int debut, neuf, sans_vieux, sans_neuf; } Morceau;    /* sans_* : pas de saut a la fin */
static int sens_inverse, espaces, forme, deja, detruit = -1;
static const char *define_nom, *sortie, *fichier_rejets, *fichier_diff;
static int sauvegarde, niveaux = -1, statut;
enum { F_AUTO, F_NORMAL, F_UNIFIE, F_CONTEXTE, F_ED };

static int egales(const char *a, const char *b)
{
    if (!espaces) return !strcmp(a, b);
    for (;;) {
        if (*a == ' ' || *a == '\t') {
            if (*b != ' ' && *b != '\t') return 0;
            while (*a == ' ' || *a == '\t') a++;
            while (*b == ' ' || *b == '\t') b++;
            continue;
        }
        if (*a != *b) return 0;
        if (!*a) return 1;
        a++; b++;
    }
}
/* les lignes du cote "cote" (anciennes ou nouvelles) se trouvent-elles a partir de i ? */
static int trouve(const Lignes *f, const Morceau *m, int i, char exclu)
{
    if (i < 0) return 0;
    for (int k = 0; k < m->l.n; k++) {
        if (m->l.l[k][0] == exclu) continue;
        if (i >= f->n || !egales(f->l[i], m->l.l[k] + 1)) return 0;
        i++;
    }
    return 1;
}
static int cherche(const Lignes *f, const Morceau *m, int attendu, char exclu, int min)
{
    for (int d = 0; d <= f->n + 1; d++) {
        if (attendu - d >= min && trouve(f, m, attendu - d, exclu)) return attendu - d;
        if (d && attendu + d >= min && attendu + d <= f->n && trouve(f, m, attendu + d, exclu)) return attendu + d;
    }
    return -1;
}
static void inverse(Morceau *m)
{
    for (int k = 0; k < m->l.n; k++) if (m->l.l[k][0] != ' ') m->l.l[k][0] = m->l.l[k][0] == '+' ? '-' : '+';
    int t = m->debut; m->debut = m->neuf; m->neuf = t;
    t = m->sans_vieux; m->sans_vieux = m->sans_neuf; m->sans_neuf = t;
}
/* remplace a la position p ; rend la position qui suit */
static int applique(Lignes *f, const Morceau *m, int p)
{
    int k = 0;
    while (k < m->l.n) {
        char g = m->l.l[k][0];
        if (g == ' ') { p++; k++; continue; }
        int na = 0, nr = 0, a[2];
        a[0] = k;
        while (k < m->l.n && m->l.l[k][0] != ' ') { if (m->l.l[k][0] == '+') na++; else nr++; k++; }
        if (!define_nom) {
            for (int j = a[0]; j < k; j++) if (m->l.l[j][0] == '-') retire(f, p);
            for (int j = a[0]; j < k; j++) if (m->l.l[j][0] == '+') insere(f, p++, m->l.l[j] + 1);
            continue;
        }
        char t[256];
        snprintf(t, sizeof t, na && !nr ? "#ifdef %s" : "#ifndef %s", define_nom);
        insere(f, p++, t);
        p += nr;
        if (na) {
            if (nr) insere(f, p++, "#else");
            for (int j = a[0]; j < k; j++) if (m->l.l[j][0] == '+') insere(f, p++, m->l.l[j] + 1);
        }
        insere(f, p++, "#endif");
    }
    return p;
}

/* ---------- lecture du fichier de differences ---------- */
static Lignes d;                    /* tout le fichier */
static int genre_a(int i)
{
    const char *s = d.l[i];
    int a, b, c, e;
    char op;
    if (!strncmp(s, "@@ -", 4)) return F_UNIFIE;
    if (!strncmp(s, "***************", 15)) return F_CONTEXTE;
    if (sscanf(s, "%d,%d%c%d,%d", &a, &b, &op, &c, &e) >= 4 && (op == 'a' || op == 'c' || op == 'd')) return F_NORMAL;
    if (sscanf(s, "%d%c%d", &a, &op, &c) == 3 && (op == 'a' || op == 'c' || op == 'd')) return F_NORMAL;
    char *f;
    strtol(s, &f, 10);
    if (f != s) {
        if (*f == ',') strtol(f + 1, &f, 10);
        if ((*f == 'a' || *f == 'c' || *f == 'd') && !f[1]) return F_ED;
    }
    return F_AUTO;
}
static void ajoute_genre(Morceau *m, char g, const char *s)
{
    size_t n = strlen(s);
    char *t = mem(NULL, n + 2);
    t[0] = g; memcpy(t + 1, s, n + 1);
    pousse(&m->l, t);
    free(t);
}
static void bornes(const char *s, int *a, int *b)
{
    char *f;
    *a = strtol(s, &f, 10);
    *b = *f == ',' ? strtol(f + 1, NULL, 10) : *a;
}
static void malforme(int i) { fprintf(stderr, "patch: differences mal formees ligne %d\n", i + 1); exit(2); }
/* lit un morceau a partir de *i ; 0 s'il n'y en a plus */
static int morceau(int *i, Morceau *m)
{
    memset(m, 0, sizeof *m);
    int k = *i;
    if (k >= d.n || genre_a(k) != forme) return 0;
    if (forme == F_UNIFIE) {
        int a, na = 1, b, nb = 1;
        const char *s = d.l[k] + 4;
        char *f;
        a = strtol(s, &f, 10); if (*f == ',') na = strtol(f + 1, &f, 10);
        if (strncmp(f, " +", 2)) malforme(k);
        b = strtol(f + 2, &f, 10); if (*f == ',') nb = strtol(f + 1, &f, 10);
        m->debut = na ? a : a + 1; m->neuf = nb ? b : b + 1;
        char avant = 0;
        for (k++; k < d.n && (na > 0 || nb > 0 || d.l[k][0] == '\\'); k++) {
            char g = d.l[k][0] ? d.l[k][0] : ' ';
            if (g == '\\') { if (avant != '+') m->sans_vieux = 1; if (avant != '-') m->sans_neuf = 1; continue; }
            avant = g;
            if (g != ' ' && g != '+' && g != '-') malforme(k);
            ajoute_genre(m, g, d.l[k][0] ? d.l[k] + 1 : "");
            na -= g != '+'; nb -= g != '-';
        }
        if (na || nb) malforme(k);
    } else if (forme == F_NORMAL) {
        const char *s = d.l[k], *op = s + strcspn(s, "acd");
        int a, b, c, e;
        bornes(s, &a, &b); bornes(op + 1, &c, &e);
        m->debut = *op == 'a' ? a + 1 : a; m->neuf = *op == 'd' ? c + 1 : c;
        k++;
        if (*op != 'a') for (int j = a; j <= b; j++, k++) { if (k >= d.n || d.l[k][0] != '<') malforme(k); ajoute_genre(m, '-', d.l[k] + (d.l[k][1] ? 2 : 1)); }
        while (k < d.n && d.l[k][0] == '\\') k++, m->sans_vieux = 1;
        if (*op == 'c') { if (k >= d.n || strcmp(d.l[k], "---")) malforme(k); k++; }
        if (*op != 'd') for (int j = c; j <= e; j++, k++) { if (k >= d.n || d.l[k][0] != '>') malforme(k); ajoute_genre(m, '+', d.l[k] + (d.l[k][1] ? 2 : 1)); }
        while (k < d.n && d.l[k][0] == '\\') k++, m->sans_neuf = 1;
    } else {
        Lignes vieux = { 0 }, neuf = { 0 };
        int a, b, c, e;
        k++;
        if (k >= d.n || strncmp(d.l[k], "*** ", 4)) malforme(k);
        bornes(d.l[k] + 4, &a, &b);
        for (k++; k < d.n && strncmp(d.l[k], "--- ", 4); k++) if (d.l[k][0] != '\\') pousse(&vieux, d.l[k]); else m->sans_vieux = 1;
        if (k >= d.n) malforme(k);
        bornes(d.l[k] + 4, &c, &e);
        for (k++; k < d.n && (d.l[k][0] == ' ' || d.l[k][0] == '+' || d.l[k][0] == '!' || d.l[k][0] == '\\') && (d.l[k][0] == '\\' || d.l[k][1] == ' ' || !d.l[k][1]); k++)
            if (d.l[k][0] != '\\') pousse(&neuf, d.l[k]); else m->sans_neuf = 1;
        /* une moitie omise : la marque d'une ligne de contexte vaut pour les deux */
        if (!neuf.n && vieux.n && vieux.l[vieux.n - 1][0] == ' ') m->sans_neuf = m->sans_vieux;
        if (!vieux.n && neuf.n && neuf.l[neuf.n - 1][0] == ' ') m->sans_vieux = m->sans_neuf;
        m->debut = a ? a : 1; m->neuf = c ? c : 1;
        /* les deux moities sont fusionnees ; l'une peut etre omise si elle n'a pas de changement */
        int i1 = 0, i2 = 0;
        while (i1 < vieux.n || i2 < neuf.n) {
            const char *x = i1 < vieux.n ? vieux.l[i1] : NULL, *y = i2 < neuf.n ? neuf.l[i2] : NULL;
#define T(s) ((s)[1] ? (s) + 2 : "")
            if (x && (*x == '-' || *x == '!')) { ajoute_genre(m, '-', T(x)); i1++; }
            else if (y && (*y == '+' || *y == '!')) { ajoute_genre(m, '+', T(y)); i2++; }
            else if (x) { ajoute_genre(m, ' ', T(x)); i1++; if (y) i2++; }
            else { ajoute_genre(m, ' ', T(y)); i2++; }
#undef T
        }
    }
    *i = k;
    return 1;
}
/* les commandes ed ; rend la ligne qui suit le script */
static int script_ed(int k, Lignes *f, int *rate)
{
    while (k < d.n) {
        char *s = d.l[k], *x;
        if (!strncmp(s, "s/", 2)) {                 /* diff -e : une ligne reduite a un point */
            if (*rate >= 0 && !strcmp(s, "s/.//") && *rate < f->n && f->l[*rate][0]) memmove(f->l[*rate], f->l[*rate] + 1, strlen(f->l[*rate]));
            k++;
            continue;
        }
        if (!strcmp(s, "a")) {                      /* reprise d'une insertion */
            for (k++; k < d.n && strcmp(d.l[k], "."); k++) insere(f, ++*rate, d.l[k]);
            k++;
            continue;
        }
        long a = strtol(s, &x, 10), b = a;
        if (x == s) break;
        if (*x == ',') b = strtol(x + 1, &x, 10);
        char op = *x;
        if (!strcmp(x, "s/.//") && a >= 1 && a <= f->n) {
            if (*f->l[a - 1]) memmove(f->l[a - 1], f->l[a - 1] + 1, strlen(f->l[a - 1]));
            *rate = a - 1; k++;
            continue;
        }
        if ((op != 'a' && op != 'c' && op != 'd') || x[1]) break;
        if (a < 0 || b < a || b > f->n || (op != 'a' && a < 1)) { fprintf(stderr, "patch: adresse hors du fichier : %s\n", s); exit(1); }
        k++;
        if (op != 'a') for (long j = a; j <= b; j++) retire(f, a - 1);
        int p = op == 'a' ? a : a - 1;
        *rate = p - 1;
        if (op != 'd') { for (; k < d.n && strcmp(d.l[k], "."); k++) { insere(f, p, d.l[k]); *rate = p++; } k++; }
    }
    return k;
}
static const char *depouille(const char *nom)
{
    if (niveaux < 0) { const char *s = strrchr(nom, '/'); return s ? s + 1 : nom; }
    for (int i = 0; i < niveaux; i++) {
        const char *s = strchr(nom, '/');
        if (!s) break;
        while (*s == '/') s++;
        nom = s;
    }
    return nom;
}
/* le nom porte par une ligne d'en-tete, coupe a la tabulation */
static char *nom_de(const char *s)
{
    while (*s == ' ') s++;
    size_t n = strcspn(s, "\t");
    char *t = mem(NULL, n + 1);
    memcpy(t, s, n); t[n] = 0;
    return t;
}
static int ecrit(const char *nom, const Lignes *f, const char *mode)
{
    FILE *o = fopen(nom, mode);
    if (!o) { perror(nom); return -1; }
    for (int i = 0; i < f->n; i++) { fputs(f->l[i], o); if (i + 1 < f->n || !f->sans_fin) fputc('\n', o); }
    return fclose(o);
}
static void usage(void) { fputs("usage: patch [-blNR] [-c|-e|-n|-u] [-d dossier] [-D nom] [-i differences] [-o sortie] [-p n] [-r rejets] [fichier]\n", stderr); exit(2); }
int main(int ac, char **av)
{
    int c;
    while ((c = getopt(ac, av, "bcd:D:ei:lnNo:p:r:Ru")) != -1) switch (c) {
        case 'b': sauvegarde = 1; break;
        case 'c': forme = F_CONTEXTE; break;
        case 'e': forme = F_ED; break;
        case 'n': forme = F_NORMAL; break;
        case 'u': forme = F_UNIFIE; break;
        case 'd': if (chdir(optarg)) { perror(optarg); return 2; } break;
        case 'D': define_nom = optarg; break;
        case 'i': fichier_diff = optarg; break;
        case 'l': espaces = 1; break;
        case 'N': deja = 1; break;
        case 'o': sortie = optarg; break;
        case 'p': niveaux = atoi(optarg); break;
        case 'r': fichier_rejets = optarg; break;
        case 'R': sens_inverse = 1; break;
        default: usage();
    }
    if (ac - optind > 1) usage();
    const char *operande = optind < ac ? av[optind] : NULL;
    FILE *in = fichier_diff ? fopen(fichier_diff, "r") : stdin;
    if (!in || lit_lignes(in, &d)) { perror(fichier_diff ? fichier_diff : "entree"); return 2; }

    int i = 0, voulu = forme, applications = 0;
    char *sorties_vues = NULL;
    Lignes sauvegardes = { 0 };
    while (i < d.n) {
        char *vieux = NULL, *neuf = NULL, *index = NULL;
        /* l'en-tete : tout ce qui precede le premier morceau */
        for (; i < d.n; i++) {
            const char *s = d.l[i];
            int g = genre_a(i);
            if (g != F_AUTO && (!voulu || g == voulu)) { forme = g; break; }
            if (!strncmp(s, "Index:", 6)) { free(index); index = nom_de(s + 6); }
            else if (!strncmp(s, "*** ", 4) && !vieux) vieux = nom_de(s + 4);
            else if (!strncmp(s, "--- ", 4)) { if (vieux) neuf = nom_de(s + 4); else vieux = nom_de(s + 4); }
            else if (!strncmp(s, "+++ ", 4)) neuf = nom_de(s + 4);
        }
        if (i >= d.n) break;
        applications++;
        /* le fichier a modifier */
        const char *cible = operande;
        struct stat st;
        const char *cands[3] = { vieux, neuf, index };
        for (int k = 0; !cible && k < 3; k++)
            if (cands[k] && strcmp(cands[k], "/dev/null") && !stat(depouille(cands[k]), &st)) cible = depouille(cands[k]);
        int creation = 0;
        if (!cible && neuf && vieux && !strcmp(vieux, "/dev/null")) cible = depouille(neuf), creation = 1;
        if (!cible) { fputs("patch: aucun fichier a modifier n'a ete trouve\n", stderr); return 2; }
        cible = strcpy(mem(NULL, strlen(cible) + 1), cible);
        detruit = neuf && !strcmp(neuf, "/dev/null");

        Lignes f = { 0 }, avant = { 0 };
        const char *source = cible;
        if (sortie && sorties_vues && !strcmp(sorties_vues, cible)) source = sortie;
        FILE *o = fopen(source, "r");
        if (o) { if (lit_lignes(o, &f)) { perror(source); return 2; } fclose(o); }
        else if (!creation && forme != F_ED && !(forme == F_UNIFIE && !strncmp(d.l[i], "@@ -0,0", 7)) && !(forme == F_NORMAL && *d.l[i] == '0')) { perror(source); return 2; }
        for (int k = 0; k < f.n; k++) pousse(&avant, f.l[k]);
        avant.sans_fin = f.sans_fin;

        Lignes rejets = { 0 };
        int nm = 0, rates = 0;
        if (forme == F_ED) { int dernier = -1; i = script_ed(i, &f, &dernier); }
        else {
            Morceau m, *tous = NULL;
            int decalage = 0, min = 0;
            while (morceau(&i, &m)) {
                if (sens_inverse) inverse(&m);
                tous = mem(tous, (nm + 1) * sizeof *tous);
                tous[nm++] = m;
            }
            if (!nm) malforme(i);
            /* deja applique : chaque morceau montre son nouveau contenu a sa nouvelle place */
            int fait = !creation && detruit != 1;
            for (int h = 0; h < nm && fait; h++) {
                int anciennes = 0, neuves = 0;
                for (int k = 0; k < tous[h].l.n; k++) { anciennes += tous[h].l.l[k][0] != '+'; neuves += tous[h].l.l[k][0] != '-'; }
                if (neuves && !trouve(&f, &tous[h], tous[h].neuf - 1, '-')) fait = 0;
                else if (anciennes && trouve(&f, &tous[h], tous[h].debut - 1, '+')) fait = 0;
            }
            if (fait && deja) nm = 0;
            else if (fait) fprintf(stderr, "patch: %s : differences deja appliquees\n", cible);
            for (int h = 0; h < nm; h++) {
                m = tous[h];
                int attendu = m.debut - 1 + decalage;
                int p = fait ? -1 : cherche(&f, &m, attendu, '+', min);
                if (p < 0) {
                    rates++;
                    if (!fait) fprintf(stderr, "patch: %s : le morceau %d ne s'applique pas\n", cible, h + 1);
                    char t[64];
                    pousse(&rejets, "***************");
                    snprintf(t, sizeof t, "@@ -%d +%d @@", m.debut, m.neuf); pousse(&rejets, t);
                    for (int k = 0; k < m.l.n; k++) pousse(&rejets, m.l.l[k]);
                    continue;
                }
                decalage = p - (m.debut - 1);
                min = applique(&f, &m, p);
                if (min >= f.n) f.sans_fin = m.sans_neuf;
                int ajout = 0;
                for (int k = 0; k < m.l.n; k++) ajout += (m.l.l[k][0] == '+') - (m.l.l[k][0] == '-');
                decalage += ajout;
            }
        }
        const char *dest = sortie ? sortie : cible;
        if (sauvegarde && !stat(dest, &st)) {
            int vue = 0;
            for (int k = 0; k < sauvegardes.n; k++) if (!strcmp(sauvegardes.l[k], dest)) vue = 1;
            if (!vue) {
                char t[1024];
                snprintf(t, sizeof t, "%s.orig", dest);
                Lignes a = { 0 };
                FILE *x = fopen(dest, "r");
                if (x) { lit_lignes(x, &a); fclose(x); ecrit(t, &a, "w"); }
                pousse(&sauvegardes, dest);
            }
        }
        if (ecrit(dest, &f, sortie && sorties_vues ? "a" : "w")) return 2;
        if (detruit == 1 && !sortie && !f.n && !sens_inverse) unlink(dest);
        if (sortie) sorties_vues = (char *)cible;
        if (rates) {
            char t[1024];
            snprintf(t, sizeof t, "%s.rej", dest);
            ecrit(fichier_rejets ? fichier_rejets : t, &rejets, "w");
            fprintf(stderr, "patch: %d morceau(x) rejete(s), voir %s\n", rates, fichier_rejets ? fichier_rejets : t);
            statut = 1;
        }
    }
    if (!applications) { fputs("patch: aucune difference reconnue\n", stderr); return 2; }
    return statut;
}
