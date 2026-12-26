/* link, unlink, what, csplit, compress, uncompress, zcat */
#include "lzw.h"

static int fait_link(int ac, char **av)
{
    if (ac != 3) return usage("link fichier nom");
    if (link(av[1], av[2])) echec("link");
    return erreur;
}
static int fait_unlink(int ac, char **av)
{
    if (ac != 2) return usage("unlink fichier");
    if (unlink(av[1])) echec(av[1]);
    return erreur;
}

/* ---------- what : chaque marque "@(#)" et ce qui la suit ---------- */
static int fait_what(int ac, char **av)
{
    int i = 1, une = 0, trouve = 0;
    if (i < ac && !strcmp(av[i], "-s")) une = 1, i++;
    if (i < ac && !strcmp(av[i], "--")) i++;
    if (i >= ac) return usage("what [-s] fichier...");
    for (; i < ac; i++) {
        FILE *f = ouvre(av[i]);
        if (!f) continue;
        printf("%s:\n", av[i]);
        int c, vu = 0;                  /* nombre de caracteres de la marque deja reconnus */
        while ((c = fgetc(f)) != EOF) {
            vu = c == "@(#)"[vu] ? vu + 1 : c == '@';
            if (vu < 4) continue;
            vu = 0; trouve = 1;
            putchar('\t');
            while ((c = fgetc(f)) != EOF && c && c != '"' && c != '>' && c != '\n' && c != '\\') putchar(c);
            putchar('\n');
            if (une) break;
        }
        ferme(f);
    }
    return erreur ? erreur : !trouve;
}

/* ---------- csplit ---------- */
struct csplit { struct lignes t; const char *prefixe; int chiffres, garde, muet, nb; };
static int csplit_piece(struct csplit *c, int de, int a)
{
    char nom[PATH_MAX];
    snprintf(nom, sizeof nom, "%s%0*d", c->prefixe, c->chiffres, c->nb);
    FILE *f = fopen(nom, "w");
    if (!f) { echec(nom); return 0; }
    long octets = 0;
    for (int i = de; i < a; i++) { fputs(c->t.v[i], f); fputc('\n', f); octets += strlen(c->t.v[i]) + 1; }
    if (fclose(f)) { echec(nom); return 0; }
    c->nb++;
    if (!c->muet) printf("%ld\n", octets);
    return 1;
}
static int fait_csplit(int ac, char **av)
{
    static const char *u = "csplit [-ks] [-f prefixe] [-n chiffres] fichier argument...";
    struct csplit c = { .prefixe = "xx", .chiffres = 2 };
    int i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'k') c.garde = 1;
            else if (*o == 's') c.muet = 1;
            else if (*o == 'f' || *o == 'n') {
                char l = *o, *v = valeur(o, &i, ac, av);
                if (!v) return usage(u);
                if (l == 'f') c.prefixe = v; else c.chiffres = atoi(v);
                break;
            } else return usage(u);
        }
    }
    if (ac - i < 2 || c.chiffres < 1 || c.chiffres > 9) return usage(u);
    char *un[1] = { av[i++] };
    lit_tout(&c.t, 1, un, 0);
    if (erreur) return erreur;
    int debut = 0, faux = 0;            /* debut : premiere ligne pas encore ecrite */
    int depuis = 0;                     /* la recherche d'un motif commence apres la ligne courante */
    for (; i < ac && !faux; i++) {
        const char *a = av[i];
        long fois = 1;
        if (i + 1 < ac && av[i + 1][0] == '{') { char *f; long r = strtol(av[i + 1] + 1, &f, 10); if (*f != '}' || r < 0) { faux = 1; break; } fois += r; }
        regex_t re; int motif = *a == '/' || *a == '%'; long decalage = 0, numero = 0;
        if (motif) {
            char e[1024], *fin = strrchr(a + 1, *a);
            if (!fin || fin - a - 1 >= (long)sizeof e) { faux = 1; break; }
            memcpy(e, a + 1, fin - a - 1); e[fin - a - 1] = 0;
            if (fin[1]) decalage = atol(fin + 1);
            if (regcomp(&re, e, REG_NOSUB)) { faux = 1; break; }
        } else if ((numero = atol(a)) <= 0) { faux = 1; break; }
        for (long k = 1; k <= fois && !faux; k++) {
            long coupe;
            if (motif) {
                int l = depuis;
                while (l < c.t.n && regexec(&re, c.t.v[l], 0, 0, 0)) l++;
                coupe = l < c.t.n ? l + decalage : -1;
                depuis = l + 1;
            } else coupe = numero * k - 1;
            if (coupe < debut || coupe > c.t.n || (!motif && coupe >= c.t.n)) { dprintf(2, "csplit: %s : hors du fichier\n", a); faux = 1; break; }
            if (*a != '%' && !csplit_piece(&c, debut, coupe)) faux = 1;
            debut = coupe;
            if (!motif) depuis = coupe + 1;
        }
        if (motif) regfree(&re);
        if (i + 1 < ac && av[i + 1][0] == '{') i++;
    }
    if (!faux && !csplit_piece(&c, debut, c.t.n)) faux = 1;
    if (faux && !c.garde) while (c.nb) {
        char nom[PATH_MAX];
        snprintf(nom, sizeof nom, "%s%0*d", c.prefixe, c.chiffres, --c.nb);
        unlink(nom);
    }
    return faux;
}

/* ---------- compress, uncompress, zcat ---------- */
/* mode 0 : compress ; 1 : uncompress ; 2 : zcat */
static int fait_compress(int ac, char **av, int mode)
{
    static const char *u = "compress [-cfv] [-b bits] [fichier...] | uncompress [-cfv] [fichier...] | zcat [fichier...]";
    int i = 1, vers_sortie = mode == 2, force = 0, bavard = 0, bits = 16;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'c') vers_sortie = 1;
            else if (*o == 'f') force = 1;
            else if (*o == 'v') bavard = 1;
            else if (*o == 'b' && !mode) { char *v = valeur(o, &i, ac, av); if (!v) return usage(u); bits = atoi(v); break; }
            else return usage(u);
        }
    }
    if (bits < 9 || bits > 16) return usage(u);
    int grossi = 0;
    do {
        const char *nom = i < ac && strcmp(av[i], "-") ? av[i] : NULL;
        char entree[PATH_MAX], sortie[PATH_MAX];
        if (nom) {
            size_t l = strlen(nom);
            int suffixe = l > 2 && !strcmp(nom + l - 2, ".Z");
            if (l + 3 > sizeof entree) { dprintf(2, "%s: nom trop long\n", nom); erreur = 1; continue; }
            snprintf(entree, sizeof entree, "%s%s", nom, mode && !suffixe ? ".Z" : "");
            if (!mode) snprintf(sortie, sizeof sortie, "%s.Z", nom);
            else snprintf(sortie, sizeof sortie, "%.*s", (int)strlen(entree) - 2, entree);
        }
        struct stat s, d;
        FILE *e = stdin, *f = stdout;
        if (nom) {
            if (!(e = fopen(entree, "r")) || fstat(fileno(e), &s)) { echec(entree); if (e) fclose(e); continue; }
            if (!vers_sortie) {
                if (!force && !stat(sortie, &d)) { dprintf(2, "%s existe deja (-f pour le remplacer)\n", sortie); erreur = 1; fclose(e); continue; }
                if (!(f = fopen(sortie, "w"))) { echec(sortie); fclose(e); continue; }
            }
        }
        int r = mode ? lzw_decomprime(e, f) : lzw_comprime(e, f, bits);
        if (r) { dprintf(2, "%s: donnees incorrectes\n", nom ? entree : "entree"); erreur = 1; }
        if (fflush(f) || ferror(f)) { echec(nom && !vers_sortie ? sortie : "sortie"); r = -1; }
        if (nom) fclose(e);
        if (!nom || vers_sortie) continue;
        fclose(f);
        if (r || stat(sortie, &d)) { unlink(sortie); continue; }
        if (!mode && !force && d.st_size >= s.st_size) { unlink(sortie); grossi = 1; continue; }    /* rien a gagner */
        chmod(sortie, s.st_mode & 07777);
        struct utimbuf t = { s.st_atime, s.st_mtime };
        utime(sortie, &t);
        if (unlink(entree)) echec(entree);
        if (bavard) dprintf(2, "%s -> %s\n", entree, sortie);
    } while (++i < ac);
    return erreur ? 1 : grossi ? 2 : 0;
}
