/* ---------- pr ---------- */
struct pr { int colonnes, travers, double_, sans_entete, fusion, largeur, longueur, marge, numero, chiffres, debut; char sepn, sep; const char *titre; int saut_page, pause, muet; char tab_e, tab_i; int pas_e, pas_i; };
/* la ligne en cours, pour -i : les blancs sont remplaces une fois la ligne complete */
static struct { char *s; size_t n, cap; } pr_l;
static void pr_car(int c)
{
    if (pr_l.n + 2 > pr_l.cap && !(pr_l.s = realloc(pr_l.s, pr_l.cap = pr_l.cap * 2 + 256))) exit(2);
    pr_l.s[pr_l.n++] = c;
}
static void pr_fin_ligne(const struct pr *o)
{
    long col = 0, blancs = 0;
    for (size_t k = 0; k < pr_l.n; k++) {
        int c = pr_l.s[k];
        if (o->pas_i && c == ' ') {
            blancs++; col++;
            if (col % o->pas_i == 0 && blancs > 1) { putchar(o->tab_i); blancs = 0; }
            continue;
        }
        for (; blancs; blancs--) putchar(' ');
        putchar(c);
        col = c == '\t' ? (col / 8 + 1) * 8 : col + 1;
    }
    for (; blancs; blancs--) putchar(' ');
    putchar('\n');
    pr_l.n = 0;
}
/* -e : les tabulations de l'entree (ou le caractere choisi) deviennent des espaces */
static void pr_developpe(const struct pr *o, struct lignes *t)
{
    for (int k = 0; k < t->n; k++) {
        if (!strchr(t->v[k], o->tab_e)) continue;
        size_t n = 0, cap = 64; char *r = malloc(cap);
        for (const char *s = t->v[k]; *s && r; s++) {
            if (n + o->pas_e + 2 > cap) r = realloc(r, cap = cap * 2 + o->pas_e);
            if (!r) break;
            if (*s != o->tab_e) r[n++] = *s;
            else do r[n++] = ' '; while (n % o->pas_e);
        }
        if (!r) exit(2);
        r[n] = 0; t->v[k] = r;
    }
}
static void pr_cellule(const struct pr *o, const char *s, long num, int larg, int derniere, long *col)
{
    long n = 0;
    if (o->numero && num) {
        char t[32]; snprintf(t, sizeof t, "%*ld%c", o->chiffres, num, o->sepn);
        for (const char *x = t; *x; x++) pr_car(*x);
        n = o->chiffres + (o->sepn == '\t' ? 8 - o->chiffres % 8 : 1);
    }
    for (; *s && (!larg || n < larg); s++, n++) pr_car(*s);
    if (!derniere) { if (o->sep) pr_car(o->sep); else for (; n <= larg; n++) pr_car(' '); }
    *col += n;
}
static void pr_pages(const struct pr *o, struct lignes *t, int nf, const char *nom, time_t date)
{
    int entete = !o->sans_entete && o->longueur > 10;
    int corps = o->longueur - (entete ? 10 : 0); if (o->double_) corps = (corps + 1) / 2;
    int nc = o->fusion ? nf : o->colonnes;
    int total = 0; for (int k = 0; k < nf; k++) if (t[k].n > total) total = t[k].n;
    int larg = nc > 1 && !o->sep ? (o->largeur - (nc - 1)) / nc : 0;
    if (nc > 1 && o->sep) larg = 0;
    if (larg < 0) larg = 1;
    char d[32]; strftime(d, sizeof d, "%b %e %H:%M %Y", localtime(&date));
    for (int page = 1, pos = 0; pos < total; page++) {
        int reste = total - pos, lignes, parpage = o->fusion ? corps : corps * nc;
        if (reste > parpage) reste = parpage;
        lignes = o->fusion ? reste : (reste + nc - 1) / nc;
        int montre = page >= o->debut;
        if (montre && o->pause && isatty(1)) {      /* -p : sonnerie, puis retour chariot au terminal */
            int f = open("/dev/tty", O_RDONLY); char c = 0;
            fflush(stdout); write(2, "\a", 1);
            while (f >= 0 && read(f, &c, 1) == 1 && c != '\n' && c != '\r') { }
            if (f >= 0) close(f);
        }
        if (montre && entete) printf("\n\n%*s%s %s Page %d\n\n\n", o->marge, "", d, o->titre ? o->titre : nom, page);
        for (int l = 0; montre && l < lignes; l++) {
            long col = 0;
            for (int k = 0; k < o->marge; k++) pr_car(' ');
            for (int c = 0; c < nc; c++) {
                const char *s = ""; long num = 0; int k;
                if (o->fusion) { k = pos + l; if (k < t[c].n) s = t[c].v[k]; if (!c) num = k + 1; }
                else {
                    k = o->travers ? l * nc + c : c * lignes + l;
                    if (k >= reste) break;
                    s = t[0].v[pos + k]; num = pos + k + 1;
                }
                int derniere = c == nc - 1 || (!o->fusion && (o->travers ? l * nc + c + 1 : (c + 1) * lignes + l) >= reste);
                pr_cellule(o, s, num, larg, derniere, &col);
                if (derniere) break;
            }
            pr_fin_ligne(o);
            if (o->double_) putchar('\n');
        }
        if (montre && o->saut_page) putchar('\f');
        else if (montre && entete) {
            int ecrites = o->double_ ? lignes * 2 : lignes, pleine = o->longueur - 10;
            for (int l = ecrites; l < pleine + 5; l++) putchar('\n');
        }
        pos += reste;
    }
}
