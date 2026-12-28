/* banner rev col cb look lorder ptx deroff roff */
#include "v7outils.h"
#include "../../sys/dev/police.h"            /* la police 5 x 7 du systeme */

COMMANDE(banner)
{
    if (ac < 2) { dprintf(2, "usage: banner mot...\n"); return 2; }
    for (int a = 1; a < ac; a++) {
        const unsigned char *s = (const unsigned char *)av[a];
        for (int y = 0; y < 7; y++) {
            char l[96];
            int n = 0;
            for (int i = 0; s[i] && i < 13; i++) {
                int c = s[i] >= 32 && s[i] < 127 ? s[i] : '?';
                for (int x = 4; x >= 0; x--) l[n++] = police[c - 32][y] >> x & 1 ? '#' : ' ';
                l[n++] = ' ';
            }
            while (n && l[n - 1] == ' ') n--;
            printf("%.*s\n", n, l);
        }
        if (a + 1 < ac) putchar('\n');
    }
    return 0;
}

static void renverse(FILE *f)
{
    char *t = NULL;
    size_t n = 0;
    while (ligne(f, &t, &n)) {
        /* les caracteres UTF-8 restent entiers */
        for (size_t i = strlen(t); i; ) {
            size_t j = i - 1;
            while (j && ((unsigned char)t[j] & 0xC0) == 0x80) j--;
            fwrite(t + j, 1, i - j, stdout);
            i = j;
        }
        putchar('\n');
    }
    free(t);
}
COMMANDE(rev) { return sur_fichiers(ac, av, 1, renverse); }

/* col : remet dans l'ordre un texte qui remonte (ESC 7, \v) ou revient en arriere (\b, \r) */
COMMANDE(col)
{
    char **pages = NULL;
    int lignes = 0, y = 0, x = 0, c;
    (void)ac; (void)av;
    while ((c = getchar()) != EOF) {
        if (c == 27) { int d = getchar(); if (d == '7' && y) y--; continue; }
        if (c == '\v') { if (y) y--; continue; }
        if (c == '\n') { y++; x = 0; continue; }
        if (c == '\r') { x = 0; continue; }
        if (c == '\b') { if (x) x--; continue; }
        if (c == '\t') { x = (x | 7) + 1; continue; }
        if (c == ' ') { x++; continue; }
        if (c < 32) continue;
        while (lignes <= y) { pages = plus(pages, (lignes + 1) * sizeof *pages); pages[lignes++] = strdup(""); }
        int n = strlen(pages[y]);
        if (x >= n) {
            pages[y] = plus(pages[y], x + 2);
            memset(pages[y] + n, ' ', x - n);
            pages[y][x + 1] = 0;
        }
        pages[y][x++] = c;
    }
    for (int i = 0; i < lignes; i++) puts(pages[i]);
    return 0;
}

/* cb : remet l'indentation d'un source C d'apres ses accolades */
static void indente(FILE *f)
{
    char *t = NULL;
    size_t n = 0;
    int niveau = 0, commentaire = 0;
    while (ligne(f, &t, &n)) {
        char *s = t;
        while (*s == ' ' || *s == '\t') s++;
        int ici = niveau - (*s == '}');
        if (!*s) { putchar('\n'); continue; }
        if (!commentaire && *s != '#') for (int i = 0; i < ici; i++) fputs("    ", stdout);
        if (commentaire) puts(t); else puts(s);
        for (char *p = s; *p; p++) {
            if (commentaire) { if (p[0] == '*' && p[1] == '/') commentaire = 0, p++; continue; }
            if (p[0] == '/' && p[1] == '/') break;
            if (p[0] == '/' && p[1] == '*') { commentaire = 1; p++; continue; }
            if (*p == '"' || *p == '\'') {
                char q = *p;
                while (p[1] && p[1] != q) p += p[1] == '\\' && p[2] ? 2 : 1;
                if (p[1]) p++;
                continue;
            }
            if (*p == '{') niveau++;
            if (*p == '}' && niveau) niveau--;
        }
    }
    free(t);
}
COMMANDE(cb) { return sur_fichiers(ac, av, 1, indente); }

/* look : lignes d'un fichier trie qui commencent par le prefixe, par dichotomie */
COMMANDE(look)
{
    if (ac != 3) { dprintf(2, "usage: look prefixe fichier_trie\n"); return 2; }
    FILE *f = fopen(av[2], "r");
    if (!f) { perror(av[2]); return 2; }
    size_t k = strlen(av[1]), n = 0;
    char *t = NULL;
    fseek(f, 0, SEEK_END);
    long bas = 0, haut = ftell(f);
    while (bas < haut) {
        long m = bas + (haut - bas) / 2;
        fseek(f, m, SEEK_SET);
        if (m) ligne(f, &t, &n);                        /* finir la ligne entamee */
        if (!ligne(f, &t, &n) || strncmp(t, av[1], k) >= 0) haut = m;
        else bas = m + 1;
    }
    fseek(f, bas, SEEK_SET);
    if (bas) ligne(f, &t, &n);
    int trouve = 0;
    while (ligne(f, &t, &n)) {
        int c = strncmp(t, av[1], k);
        if (!c) puts(t), trouve = 1;
        else if (c > 0) break;
    }
    fclose(f);
    free(t);
    return !trouve;
}

/* lorder : paires "utilisateur fournisseur" d'apres nm, a donner a tsort */
struct symbole { char *nom; int fichier, defini; };
COMMANDE(lorder)
{
    struct symbole *s = NULL;
    int nb = 0;
    if (ac < 2) { dprintf(2, "usage: lorder objet...\n"); return 2; }
    for (int i = 1; i < ac; i++) {
        int tube[2], etat;
        if (pipe(tube)) { perror("lorder"); return 1; }
        pid_t p = fork();
        if (!p) {
            dup2(tube[1], 1); close(tube[0]); close(tube[1]);
            execlp("nm", "nm", "-g", "-P", av[i], (char *)NULL);
            perror("nm"); _exit(127);
        }
        close(tube[1]);
        FILE *f = fdopen(tube[0], "r");
        char *t = NULL;
        size_t n = 0;
        while (ligne(f, &t, &n)) {
            char *espace = strchr(t, ' ');
            if (!espace) continue;
            *espace = 0;
            s = plus(s, (nb + 1) * sizeof *s);
            s[nb++] = (struct symbole){ strdup(t), i, espace[1] != 'U' };
        }
        fclose(f);
        if (waitpid(p, &etat, 0) < 0 || etat) return 1;
        printf("%s %s\n", av[i], av[i]);
    }
    for (int u = 0; u < nb; u++) {
        if (s[u].defini) continue;
        for (int d = 0; d < nb; d++)
            if (s[d].defini && s[d].fichier != s[u].fichier && !strcmp(s[d].nom, s[u].nom)) {
                printf("%s %s\n", av[s[u].fichier], av[s[d].fichier]);
                break;
            }
    }
    return 0;
}

/* ptx : index permute, chaque mot d'une ligne au milieu a son tour */
struct entree { const char *texte; int debut, rang; };
static struct entree *entrees;
static int nb_entrees;
static void indexe(FILE *f)
{
    char *t = NULL;
    size_t n = 0;
    while (ligne(f, &t, &n)) {
        const char *copie = strdup(t);
        for (int i = 0; copie[i]; i++) {
            if (!isalnum((unsigned char)copie[i]) || (i && isalnum((unsigned char)copie[i - 1]))) continue;
            int k = 0;
            while (isalnum((unsigned char)copie[i + k])) k++;
            static const char *const vides[] = { "a", "an", "and", "of", "the", "to", "de", "des", "du", "la", "le", "les", "un", "une", "et" };
            size_t v = 0;
            for (; v < sizeof vides / sizeof *vides; v++)
                if ((int)strlen(vides[v]) == k && !strncasecmp(vides[v], copie + i, k)) break;
            if (v < sizeof vides / sizeof *vides) continue;
            entrees = plus(entrees, (nb_entrees + 1) * sizeof *entrees);
            entrees[nb_entrees] = (struct entree){ copie, i, nb_entrees };
            nb_entrees++;
        }
    }
    free(t);
}
static int compare_entrees(const void *a, const void *b)
{
    const struct entree *x = a, *y = b;
    int c = strcasecmp(x->texte + x->debut, y->texte + y->debut);
    return c ? c : x->rang - y->rang;
}
COMMANDE(ptx)
{
    int r = sur_fichiers(ac, av, 1, indexe);
    qsort(entrees, nb_entrees, sizeof *entrees, compare_entrees);
    for (int i = 0; i < nb_entrees; i++) {
        const struct entree *e = &entrees[i];
        int avant = e->debut > 32 ? 32 : e->debut;
        printf("%32.*s  %.44s\n", avant, e->texte + e->debut - avant, e->texte + e->debut);
    }
    return r;
}

/* deroff : retire les demandes et les echappements de roff */
static void nettoie(FILE *f)
{
    char *t = NULL;
    size_t n = 0;
    int bloc = 0;                                       /* entre .TS/.TE ou .EQ/.EN */
    while (ligne(f, &t, &n)) {
        if (t[0] == '.' || t[0] == '\'') {
            if (!strncmp(t + 1, "TS", 2) || !strncmp(t + 1, "EQ", 2)) bloc = 1;
            if (!strncmp(t + 1, "TE", 2) || !strncmp(t + 1, "EN", 2)) bloc = 0;
            if ((!strncmp(t + 1, "SH", 2) || !strncmp(t + 1, "B ", 2) || !strncmp(t + 1, "I ", 2)) && t[3]) puts(t + 3 + (t[3] == ' '));
            continue;
        }
        if (bloc) continue;
        for (char *p = t; *p; p++) {
            if (*p != '\\') { putchar(*p); continue; }
            if (!p[1]) break;
            p++;
            if (*p == 'f' && p[1]) p++;                          /* police */
            else if (*p == '(' && p[1] && p[2]) p += 2;          /* caractere special */
            else if (*p == 's') { if (p[1] == '+' || p[1] == '-') p++; while (isdigit((unsigned char)p[1])) p++; }
            else if (*p == '\\' || *p == '-') putchar(*p);
        }
        putchar('\n');
    }
    free(t);
}
COMMANDE(deroff) { return sur_fichiers(ac, av, 1, nettoie); }

/* roff : mise en page pour terminal. Demandes : .ll .in .ti .br .sp .ce .nf .fi .na .ad .pl .bp */
static int largeur = 65, marge, marge_une = -1, centre, rempli = 1, justifie = 1, page, rang;
static char mots[1024];
static int longueur;

static void sort_ligne(const char *s)
{
    puts(s);
    if (page && ++rang >= page) rang = 0;
}
static void vide(int fin)
{
    if (!longueur) return;
    int m = marge_une >= 0 ? marge_une : marge, place = largeur - m, trous = 0;
    char l[2048];
    int n = 0;
    for (int i = 0; i < m && i < 200; i++) l[n++] = ' ';
    for (int i = 0; i < longueur; i++) trous += mots[i] == ' ';
    int ajout = !fin && justifie && trous && place > longueur ? place - longueur : 0, t = 0;
    for (int i = 0; i < longueur && n < 2040; i++) {
        l[n++] = mots[i];
        if (mots[i] == ' ' && ajout) {
            int k = ajout * (t + 1) / trous - ajout * t / trous;
            t++;
            while (k-- > 0 && n < 2040) l[n++] = ' ';
        }
    }
    l[n] = 0;
    sort_ligne(l);
    longueur = 0; marge_une = -1;
}
static void ajoute_mot(const char *s, int k)
{
    int place = largeur - (marge_une >= 0 ? marge_une : marge);
    if (longueur && longueur + 1 + k > place) vide(0);
    if (k > (int)sizeof mots - 2) k = sizeof mots - 2;
    if (longueur + k + 1 >= (int)sizeof mots) vide(0);
    if (longueur) mots[longueur++] = ' ';
    memcpy(mots + longueur, s, k);
    longueur += k;
}
static void demande(const char *t)
{
    char nom[3] = { t[1], t[1] ? t[2] : 0, 0 };
    const char *a = t + 1 + strlen(nom);
    while (*a == ' ') a++;
    int n = atoi(a), rel = *a == '+' || *a == '-';
    if (!strcmp(nom, "ll")) vide(1), largeur = *a ? (rel ? largeur + n : n) : 65;
    else if (!strcmp(nom, "in")) vide(1), marge = rel ? marge + n : n;
    else if (!strcmp(nom, "ti")) vide(1), marge_une = rel ? marge + n : n;
    else if (!strcmp(nom, "br")) vide(1);
    else if (!strcmp(nom, "sp")) { vide(1); for (int i = 0; i < (*a ? n : 1) && i < 100; i++) sort_ligne(""); }
    else if (!strcmp(nom, "ce")) vide(1), centre = *a ? n : 1;
    else if (!strcmp(nom, "nf")) vide(1), rempli = 0;
    else if (!strcmp(nom, "fi")) vide(1), rempli = 1;
    else if (!strcmp(nom, "na")) justifie = 0;
    else if (!strcmp(nom, "ad")) justifie = 1;
    else if (!strcmp(nom, "pl")) page = n;
    else if (!strcmp(nom, "bp")) { vide(1); while (page && rang) sort_ligne(""); }
    if (largeur < 10) largeur = 10;
    if (largeur > 200) largeur = 200;
    if (marge < 0) marge = 0;
    if (marge > largeur - 5) marge = largeur - 5;
    if (marge_une > largeur - 5) marge_une = largeur - 5;
}
static void compose(FILE *f)
{
    char *t = NULL;
    size_t n = 0;
    while (ligne(f, &t, &n)) {
        if (t[0] == '.') { demande(t); continue; }
        if (centre) {
            int m = (largeur - (int)strlen(t)) / 2;
            printf("%*s%s\n", m > 0 ? m : 0, "", t);
            centre--;
            continue;
        }
        if (!rempli) { printf("%*s%s\n", marge, "", t); continue; }
        if (!*t) { vide(1); sort_ligne(""); continue; }
        if (*t == ' ') vide(1);
        for (char *p = t; *p; ) {
            while (*p == ' ') p++;
            char *d = p;
            while (*p && *p != ' ') p++;
            if (p > d) ajoute_mot(d, p - d);
        }
    }
    free(t);
}
COMMANDE(roff)
{
    int r = sur_fichiers(ac, av, 1, compose);
    vide(1);
    return r;
}
