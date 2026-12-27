/* ---------- ndbm : tout est charge en memoire, ecrit a la fermeture et apres chaque changement ---------- */
struct paire { datum c, v; };
struct __dbm { char *fichier; int ecriture, erreur, n, parcours; mode_t mode; struct paire *p; void *rendu; };
static void *copie_d(datum d) { void *p = malloc(d.dsize ? d.dsize : 1); if (p) memcpy(p, d.dptr, d.dsize); return p; }
static int cherche(DBM *b, datum c)
{
    for (int i = 0; i < b->n; i++) if (b->p[i].c.dsize == c.dsize && !memcmp(b->p[i].c.dptr, c.dptr, c.dsize)) return i;
    return -1;
}
static int sauve(DBM *b)
{
    FILE *f = fopen(b->fichier, "w");
    if (!f) { b->erreur = 1; return -1; }
    for (int i = 0; i < b->n; i++) {
        size_t l[2] = { b->p[i].c.dsize, b->p[i].v.dsize };
        fwrite(l, sizeof l, 1, f);
        fwrite(b->p[i].c.dptr, 1, l[0], f);
        fwrite(b->p[i].v.dptr, 1, l[1], f);
    }
    if (ferror(f) | fclose(f)) { b->erreur = 1; return -1; }
    return 0;
}
static int ajoute_paire(DBM *b, datum c, datum v)
{
    struct paire *p = realloc(b->p, (b->n + 1) * sizeof *p);
    if (!p) return -1;
    b->p = p;
    p[b->n] = (struct paire){ { copie_d(c), c.dsize }, { copie_d(v), v.dsize } };
    if (!p[b->n].c.dptr || !p[b->n].v.dptr) return -1;
    b->n++;
    return 0;
}
DBM *dbm_open(const char *nom, int drapeaux, mode_t mode)
{
    DBM *b = calloc(1, sizeof *b);
    char *pag = NULL;
    if (!b || asprintf(&b->fichier, "%s.pag", nom) < 0 || asprintf(&pag, "%s.dir", nom) < 0) return NULL;
    b->ecriture = (drapeaux & O_ACCMODE) != O_RDONLY;
    int f = open(b->fichier, b->ecriture ? (drapeaux & ~O_ACCMODE) | O_RDWR : O_RDONLY, mode);
    if (f < 0) goto non;
    /* le fichier .dir n'est qu'une marque : tout est dans .pag */
    if (b->ecriture) { int d = open(pag, O_WRONLY | O_CREAT, mode); if (d >= 0) close(d); }
    FILE *s = fdopen(f, "r");
    if (!s) { close(f); goto non; }
    size_t l[2];
    while (fread(l, sizeof l, 1, s) == 1) {
        if (l[0] > 1 << 20 || l[1] > 1 << 20) break;
        datum c = { malloc(l[0] + 1), l[0] }, v = { malloc(l[1] + 1), l[1] };
        if (!c.dptr || !v.dptr || fread(c.dptr, 1, l[0], s) != l[0] || fread(v.dptr, 1, l[1], s) != l[1] || ajoute_paire(b, c, v)) { b->erreur = 1; break; }
        free(c.dptr); free(v.dptr);
    }
    fclose(s);
    free(pag);
    return b;
non:
    free(pag); free(b->fichier); free(b);
    return NULL;
}
