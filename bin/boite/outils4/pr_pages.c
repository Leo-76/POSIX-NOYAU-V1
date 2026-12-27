/* ---------- pr ---------- */
struct pr { int colonnes, travers, double_, sans_entete, fusion, largeur, longueur, marge, numero, chiffres, debut; char sepn, sep; const char *titre; };
static void pr_cellule(const struct pr *o, const char *s, long num, int larg, int derniere, long *col)
{
    long n = 0;
    if (o->numero && num) { printf("%*ld%c", o->chiffres, num, o->sepn); n = o->chiffres + (o->sepn == '\t' ? 8 - o->chiffres % 8 : 1); }
    for (; *s && (!larg || n < larg); s++, n++) putchar(*s);
    if (!derniere) { if (o->sep) putchar(o->sep); else for (; n <= larg; n++) putchar(' '); }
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
        if (montre && entete) printf("\n\n%*s%s %s Page %d\n\n\n", o->marge, "", d, o->titre ? o->titre : nom, page);
        for (int l = 0; montre && l < lignes; l++) {
            long col = 0;
            printf("%*s", o->marge, "");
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
            putchar('\n');
            if (o->double_) putchar('\n');
        }
        if (montre && entete) {
            int ecrites = o->double_ ? lignes * 2 : lignes, pleine = o->longueur - 10;
            for (int l = ecrites; l < pleine + 5; l++) putchar('\n');
        }
        pos += reste;
    }
}
