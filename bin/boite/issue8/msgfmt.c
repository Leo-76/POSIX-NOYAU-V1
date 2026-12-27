/* ---------- msgfmt ---------- */
/* suite des conversions d'un format printf, pour comparer msgid et msgstr */
static void conversions(const char *s, char *d, size_t n)
{
    size_t k = 0;
    while ((s = strchr(s, '%'))) {
        s++;
        if (*s == '%') { s++; continue; }
        s += strspn(s, "-+ #0123456789.$*'");
        while (*s && strchr("hljztL", *s) && k + 1 < n) d[k++] = *s++;
        if (*s && k + 1 < n) d[k++] = *s++;
    }
    d[k] = 0;
}
static void po_controle(struct po *p)
{
    unsigned long npl = 0;
    for (int i = 0; i < p->n; i++)
        if (!p->m[i].cle[0]) { const char *x = strstr(p->m[i].texte, "nplurals="); if (x) npl = strtoul(x + 9, NULL, 10); }
    for (int i = 0; i < p->n; i++) {
        struct message *m = &p->m[i];
        if (!m->cle[0] || m->flou) continue;
        const char *id = m->cle, *t = m->texte;
        if (strlen(m->cle) < m->lc && npl && (unsigned long)m->formes != npl) po_faute(p, m->ligne, "nombre de formes different de nplurals");
        if (strlen(m->cle) < m->lc) id = m->cle + strlen(m->cle) + 1;
        for (int k = 0; k < m->formes; k++, t += strlen(t) + 1) {
            size_t a = strlen(id), b = strlen(t);
            if (!b) continue;
            if ((*id == '\n') != (*t == '\n')) po_faute(p, m->ligne, "msgid et msgstr ne commencent pas tous deux par un saut de ligne");
            if ((a && id[a - 1] == '\n') != (t[b - 1] == '\n')) po_faute(p, m->ligne, "msgid et msgstr ne finissent pas tous deux par un saut de ligne");
            if (m->format_c) {
                char x[64], y[64]; conversions(id, x, sizeof x); conversions(t, y, sizeof y);
                if (strcmp(x, y)) po_faute(p, m->ligne, "conversions de format differentes");
            }
        }
    }
}
static int mo_ordre(const void *a, const void *b) { return strcmp((*(struct message *const *)a)->cle, (*(struct message *const *)b)->cle); }
static void mot_le(FILE *f, unsigned long v) { for (int i = 0; i < 4; i++, v >>= 8) fputc(v & 255, f); }
static int mo_ecrit(const char *chemin, struct message **v, int n)
{
    FILE *f = strcmp(chemin, "-") ? fopen(chemin, "w") : stdout;
    if (!f) { echec(chemin); return -1; }
    unsigned long o = 28, t = o + 8UL * n, pos = t + 8UL * n;
    mot_le(f, 0x950412de); mot_le(f, 0); mot_le(f, n); mot_le(f, o); mot_le(f, t); mot_le(f, 0); mot_le(f, pos);
    for (int i = 0; i < n; i++) { mot_le(f, v[i]->lc); mot_le(f, pos); pos += v[i]->lc + 1; }
    for (int i = 0; i < n; i++) { mot_le(f, v[i]->lt); mot_le(f, pos); pos += v[i]->lt + 1; }
    for (int i = 0; i < n; i++) fwrite(v[i]->cle, 1, v[i]->lc + 1, f);
    for (int i = 0; i < n; i++) fwrite(v[i]->texte, 1, v[i]->lt + 1, f);
    int r = fflush(f) || ferror(f);
    if (f != stdout) fclose(f);
    if (r) echec(chemin);
    return r ? -1 : 0;
}
static int fait_msgfmt(int ac, char **av)
{
    static const char *u = "msgfmt [-cfSv] [-D repertoire] [-o fichier] fichier.po...";
    static struct po p;
    int i = 1, controle = 0, flous = 0, suffixe = 0, bavard = 0; const char *sortie = NULL, *dossier = NULL;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'c') controle = 1; else if (*o == 'f') flous = 1; else if (*o == 'S') suffixe = 1; else if (*o == 'v') bavard = 1;
            else if (*o == 'D' || *o == 'o') {
                char l = *o, *v = valeur(o, &i, ac, av);
                if (!v) return usage(u);
                if (l == 'D') dossier = v; else sortie = v;
                break;
            } else return usage(u);
        }
    }
    if (i >= ac) return usage(u);
    for (; i < ac; i++) {
        char t[PATH_MAX];
        const char *nom = av[i];
        if (dossier && *nom != '/' && strcmp(nom, "-")) { snprintf(t, sizeof t, "%s/%s", dossier, nom); nom = strdup(t); }
        po_lit(&p, nom);
    }
    if (controle) po_controle(&p);
    if (p.fautes) return 1;
    struct message **v = malloc((p.n + 1) * sizeof *v);
    char *fait = calloc(p.n + 1, 1);
    if (!v || !fait) return 2;
    int traduits = 0, flou = 0, vides = 0;
    for (int k = 0; k < p.n; k++) {
        struct message *m = &p.m[k];
        if (!m->cle[0]) continue;
        if (m->flou) flou++; else if (!m->texte[0]) vides++; else traduits++;
    }
    /* un fichier par domaine ; avec -o, les directives domain sont ignorees */
    int ecrits = 0;
    for (int d = 0; d < p.n || (!p.n && !ecrits); d++) {
        if (p.n && fait[d]) continue;
        const char *dom = p.n ? p.m[d].dom : "";
        int n = 0;
        for (int k = d; k < p.n; k++) {
            if (!sortie && strcmp(p.m[k].dom, dom)) continue;
            fait[k] = 1;
            struct message *m = &p.m[k];
            if (m->texte[0] && (!m->flou || flous || !m->cle[0])) v[n++] = m;
        }
        qsort(v, n, sizeof *v, mo_ordre);
        for (int k = 1; k < n; k++)
            if (!strcmp(v[k - 1]->cle, v[k]->cle)) { memmove(v + k, v + k + 1, (n - k - 1) * sizeof *v); n--; k--; }
        char chemin[PATH_MAX];
        const char *base = sortie ? sortie : *dom ? dom : "messages";
        size_t l = strlen(base);
        int a_mo = l > 3 && !strcmp(base + l - 3, ".mo");
        snprintf(chemin, sizeof chemin, "%s%s", base, strcmp(base, "-") && !a_mo && (suffixe || !sortie) ? ".mo" : "");
        if (mo_ecrit(chemin, v, n)) return 1;
        ecrits++;
    }
    if (bavard) dprintf(2, "%d messages traduits, %d flous, %d non traduits\n", traduits, flou, vides);
    return erreur;
}
