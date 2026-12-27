/* ---------- champs et jokers ---------- */
static int trie(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }
static void ajoute_champ(struct liste *res, const char *s, const char *f, size_t n)
{
    int joker = 0;
    for (size_t i = 0; i < n; i++) if (!((f[i] - 1) & CITE) && strchr("*?[", s[i])) joker = 1;
    if (joker && !opt_f) {
        struct tampon m = { 0 }; ajoute_s(&m, "");
        for (size_t i = 0; i < n; i++) { if ((f[i] - 1) & CITE && strchr("*?[]\\", s[i])) ajoute(&m, '\\'); ajoute(&m, s[i]); }
        char *barre = strrchr(m.s, '/'), dir[PATH_MAX] = ".";
        const char *dernier = barre ? barre + 1 : m.s;
        if (barre) {
            int k = 0;
            for (char *p = m.s; p <= barre && k < PATH_MAX - 1; p++) { if (*p == '\\' && p < barre) p++; dir[k++] = *p; }
            dir[k] = 0;
        }
        int debut = res->n;
        DIR *d = opendir(dir); struct dirent *e;
        while (d && (e = readdir(d))) {
            if (e->d_name[0] == '.' && dernier[0] != '.') continue;
            if (fnmatch(dernier, e->d_name, 0)) continue;
            struct tampon t = { 0 }; ajoute_s(&t, barre ? dir : ""); ajoute_s(&t, e->d_name);
            pousse(res, t.s);
        }
        if (d) closedir(d);
        free(m.s);
        if (res->n > debut) { qsort(res->v + debut, res->n - debut, sizeof *res->v, trie); return; }
    }
    pousse(res, copie(s, n));
}
