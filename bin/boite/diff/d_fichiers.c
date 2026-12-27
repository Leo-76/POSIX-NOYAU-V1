/* 0 identiques, 1 differents, 2 erreur ; "annonce" : on est dans un dossier */
static int d_fichiers(const char *na, const char *nb, int annonce)
{
    struct fich a, b;
    if (d_lit(na, &a)) return 2;
    if (d_lit(nb, &b)) { d_libere(&a); return 2; }
    int r = 0;
    if (a.binaire || b.binaire) {
        if (a.n != b.n || !a.binaire != !b.binaire || (a.binaire && memcmp(a.donnees, b.donnees, a.n))) {
            printf("Binary files %s and %s differ\n", na, nb);
            r = 1;
        }
        goto fin;
    }
    d_ota = calloc(a.n + 1, 1); d_mis = calloc(b.n + 1, 1);
    int *v = malloc(2 * (size_t)(a.n + b.n + 4) * sizeof *v);
    struct bloc *h = malloc((a.n + b.n + 1) * sizeof *h);
    if (!d_ota || !d_mis || !v || !h) { echec("diff"); r = 2; goto fin; }
    int milieu = (a.n + b.n + 4) / 2 + 1;
    int *w = malloc(2 * (size_t)(a.n + b.n + 4) * sizeof *w);
    if (!w) { echec("diff"); r = 2; goto fin; }
    d_av = v + milieu; d_ar = w + milieu; d_fa = &a; d_fb = &b;
    d_compare(0, a.n, 0, b.n);
    int nh = 0;
    for (int i = 0, j = 0; i < a.n || j < b.n; ) {
        if (i < a.n && j < b.n && !d_ota[i] && !d_mis[j]) { i++; j++; continue; }
        struct bloc c = { i, i, j, j };
        while (i < a.n && d_ota[i]) i++;
        while (j < b.n && d_mis[j]) j++;
        c.a1 = i; c.b1 = j;
        h[nh++] = c;
    }
    if (nh) {
        r = 1;
        if (annonce) printf("diff%s %s %s\n", d_options, na, nb);
        if (!d_format) d_normal(&a, &b, h, nh);
        else if (d_format == 'e' || d_format == 'f') d_ed(&b, h, nh);
        else d_contextuel(&a, &b, h, nh, na, nb);
    }
    free(d_ota); free(d_mis); free(v); free(w); free(h);
fin:
    d_libere(&a); d_libere(&b);
    return r;
}
