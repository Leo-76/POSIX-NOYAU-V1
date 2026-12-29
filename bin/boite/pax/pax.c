/* ---------- la commande ---------- */
/* -a : se placer sur la marque de fin de l'archive existante, en retenant les dates pour -u */
static int pax_prolonge(struct pax *x)
{
    static struct membre m; long long reste; int voulu = x->format, dit = x->forme_dite, r;
    struct stat s;
    if (fstat(x->fd, &s) || !s.st_size) return 0;
    pax_devine(x);
    long long fin = 0;
    while ((r = pax_suivant(x, &m, &reste)) > 0) {
        size_t n = strlen(m.nom);
        while (n > 1 && m.nom[n - 1] == '/') m.nom[--n] = 0;
        if (x->ndans == x->capdans) x->dans = realloc(x->dans, (x->capdans = x->capdans * 2 + 16) * sizeof *x->dans);
        x->dans[x->ndans].nom = strdup(m.nom); x->dans[x->ndans++].date = m.date;
        if (pax_saute(x, reste)) return -1;
        fin = x->position;
    }
    if (r < 0) { dprintf(2, "pax: l'archive existante est abimee\n"); return -1; }
    int trouve = x->format;
    if (dit && (voulu == PAX_CPIO) != (trouve == PAX_CPIO)) { dprintf(2, "pax: l'archive n'a pas ce format\n"); return -1; }
    if (dit) x->format = voulu;
    if (lseek(x->fd, fin, SEEK_SET) < 0 || ftruncate(x->fd, fin)) { echec("pax"); return -1; }
    x->position = fin; x->rempli = x->lu = 0;
    return 0;
}
/* -o mot[=valeur][,...] */
static int pax_options(struct pax *x, char *v)
{
    while (v && *v) {
        char *suite = strncmp(v, "listopt=", 8) ? strchr(v, ',') : NULL;    /* listopt prend le reste */
        if (suite) *suite++ = 0;
        if (!strncmp(v, "listopt=", 8)) x->listopt = v + 8;
        else if (!strncmp(v, "delete=", 7) && x->neff < 8) x->efface[x->neff++] = v + 7;
        else if (strstr(v, ":=") && x->nimp < 16) x->impose[x->nimp++] = v;
        else if (!strcmp(v, "times")) x->temps_pax = 1;
        else if (!strcmp(v, "linkdata") || !strncmp(v, "exthdr.name=", 12) || !strncmp(v, "globexthdr.name=", 16)) {
            dprintf(2, "pax: -o %s n'est pas pris en charge\n", v); return -1;
        } else { dprintf(2, "pax: -o %s inconnu\n", v); return -1; }
        v = suite;
    }
    return 0;
}
static int pax_ajoute_subst(struct pax *x, char *v)
{
    if (x->nsubs == 16 || !*v) return -1;
    char d = *v++, *part[2], *p = v;
    for (int k = 0; k < 2; k++) {
        char *e = part[k] = p, *s = p;
        while (*s && *s != d) { if (*s == '\\' && s[1] == d) s++; else if (*s == '\\' && s[1]) *e++ = *s++; *e++ = *s++; }
        if (*s != d) return -1;
        p = s + 1; *e = 0;
    }
    int n = x->nsubs;
    if (regcomp(&x->subs[n].e, part[0], 0)) return -1;
    x->subs[n].par = part[1];
    for (; *p; p++) if (*p == 'g') x->subs[n].g = 1; else if (*p == 'p') x->subs[n].p = 1; else return -1;
    x->nsubs++;
    return 0;
}
static int fait_pax(int ac, char **av)
{
    static struct pax x; int i = 1, lire = 0, ecrire = 0, ajouter = 0; const char *archive = NULL;
    static const char *u = "pax [-cdnv] [-H|-L] [-f archive] [-o options] [-s remplacement] [motif...] ; "
        "pax -r [-cdiknuv] [-p droits] [...] ; pax -w [-adituvX] [-b taille] [-x cpio|pax|ustar] [...] ; pax -rw [-diklntuvX] fichier... repertoire";
    x.garde_date = x.garde_acces = 0; x.garde_date = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'r') lire = 1; else if (*o == 'w') ecrire = 1; else if (*o == 'v') x.verbeux = 1;
            else if (*o == 'a') ajouter = 1; else if (*o == 'c') x.contraire = 1; else if (*o == 'i') x.interactif = 1;
            else if (*o == 'l') x.liens_durs = 1; else if (*o == 'n') x.premier = 1; else if (*o == 'u') x.plus_neuf = 1;
            else if (*o == 't') x.atime = 1; else if (*o == 'X') x.un_disque = 1;
            else if (*o == 'H' || *o == 'L') x.suivre = *o;
            else if (*o == 'k') x.sans_ecraser = 1; else if (*o == 'd') x.seul = 1;
            else if (strchr("bfopsx", *o)) {
                char l = *o, *v = valeur(o, &i, ac, av);
                if (!v) return usage(u);
                if (l == 'f') archive = v;
                else if (l == 'o') { if (pax_options(&x, v)) return 1; }
                else if (l == 's') { if (pax_ajoute_subst(&x, v)) { dprintf(2, "pax: -s : remplacement incorrect\n"); return 1; } }
                else if (l == 'b') {
                    char *f; unsigned long n = strtoul(v, &f, 10);
                    if (*f == 'b') n *= 512, f++; else if (*f == 'k') n *= 1024, f++; else if (*f == 'm') n *= 1048576, f++;
                    if (*f || n < 512 || n % 512 || n > 32256) { dprintf(2, "pax: -b : taille de bloc incorrecte\n"); return 1; }
                    x.bloc = n;
                } else if (l == 'p') {
                    for (; *v; v++)
                        if (*v == 'a') x.garde_acces = -1; else if (*v == 'm') x.garde_date = 0;
                        else if (*v == 'p') x.garde_perms = 1; else if (*v == 'o') x.garde_proprio = 1;
                        else if (*v == 'e') x.garde_perms = x.garde_proprio = x.garde_date = x.garde_acces = 1;
                        else { dprintf(2, "pax: -p : lettre inconnue %c\n", *v); return 1; }
                } else {
                    if (!strcmp(v, "ustar")) x.format = PAX_USTAR; else if (!strcmp(v, "cpio")) x.format = PAX_CPIO;
                    else if (!strcmp(v, "pax")) x.format = PAX_PAX;
                    else { dprintf(2, "pax: format inconnu : %s\n", v); return 1; }
                    x.forme_dite = 1;
                }
                break;
            } else { dprintf(2, "pax: -%c non pris en charge\n", *o); return 1; }
        }
    }
    if (x.garde_acces < 0) x.garde_acces = 0;
    if (!x.forme_dite) x.format = PAX_USTAR;
    if (!x.bloc) x.bloc = x.forme_dite && x.format == PAX_CPIO ? 5120 : 10240;
    size_t cap = x.bloc > 32256 ? x.bloc : 32256;
    x.tampon = malloc(cap);
    int dit_t = x.atime;
    struct stat s;
    if (lire && ecrire) {                       /* copie */
        if (ac - i < 2 || archive || x.forme_dite) return usage(u);
        const char *dest = av[ac - 1];
        if (stat(dest, &s) || !S_ISDIR(s.st_mode)) { dprintf(2, "pax: %s n'est pas un repertoire\n", dest); return 1; }
        if (x.liens_durs) {
            for (; i < ac - 1; i++) {
                char but[PATH_MAX]; struct stat a;
                if (lstat(av[i], &a)) { echec(av[i]); continue; }
                if (!S_ISREG(a.st_mode)) { dprintf(2, "pax: -l : %s n'est pas un fichier ordinaire, non lie\n", av[i]); erreur = 1; continue; }
                snprintf(but, sizeof but, "%s/%s", dest, av[i]);
                pax_parents(but);
                if (!lstat(but, &a)) { if (x.sans_ecraser) continue; unlink(but); }
                if (link(av[i], but)) echec(but); else if (x.verbeux) dprintf(2, "%s\n", av[i]);
            }
            return erreur;
        }
        /* l'archive passe par un fichier temporaire ; le format pax garde les noms longs */
        char t[] = "/tmp/paxXXXXXX";
        if ((x.fd = mkstemp(t)) < 0) { echec("pax"); return 1; }
        unlink(t);
        fstat(x.fd, &s); x.archive = s.st_ino;
        x.format = PAX_PAX; x.temps_pax = 1;
        int maj = x.plus_neuf, verb = x.verbeux, inter = x.interactif, nsubs = x.nsubs;
        x.plus_neuf = 0; x.verbeux = 0; x.garde_acces = dit_t;
        for (; i < ac - 1; i++) x.operande = 1, pax_ajoute(&x, av[i]);
        pax_fin_archive(&x);
        lseek(x.fd, 0, SEEK_SET);
        x.archive = 0; x.rempli = x.lu = 0; x.position = 0; x.nvus = 0; x.garde_acces = 0;
        x.plus_neuf = maj; x.verbeux = verb; x.interactif = 0; (void)inter; (void)nsubs; x.nsubs = 0;
        if (chdir(dest)) { echec(dest); return 1; }
        return pax_parcourt(&x, 1) | erreur;
    }
    if (ecrire) {
        if (dit_t) x.garde_acces = 1; else x.garde_acces = 0;
        x.fd = archive ? open(archive, ajouter ? O_RDWR | O_CREAT : O_WRONLY | O_CREAT | O_TRUNC, 0666) : 1;
        if (x.fd < 0) { echec(archive); return 1; }
        if (ajouter) {
            if (!archive) { dprintf(2, "pax: -a demande -f archive\n"); return 1; }
            if (pax_prolonge(&x)) return 1;
        }
        if (archive && !fstat(x.fd, &s)) x.archive = s.st_ino;
        if (i < ac) for (; i < ac; i++) x.operande = 1, pax_ajoute(&x, av[i]);
        else {                                  /* noms lus sur l'entree, sans descendre */
            char *l = NULL; size_t n = 0; x.seul = 1;
            while (ligne_de(stdin, &l, &n)) if (*l) pax_ajoute(&x, l);
        }
        pax_fin_archive(&x);
        return erreur;
    }
    x.fd = archive ? open(archive, O_RDONLY) : 0;
    if (x.fd < 0) { echec(archive); return 1; }
    x.motifs = av + i; x.nm = ac - i; x.trouves = calloc(x.nm + 1, sizeof *x.trouves);
    return pax_parcourt(&x, lire);
}
