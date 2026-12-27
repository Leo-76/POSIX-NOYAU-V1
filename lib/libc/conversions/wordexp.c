int wordexp(const char *mots, wordexp_t *w, int fl)
{
    int e = examine(mots, fl & WRDE_NOCMD);
    if (e) return e;
    if (fl & WRDE_REUSE && !(fl & WRDE_APPEND)) wordfree(w);
    size_t debut = fl & WRDE_DOOFFS ? w->we_offs : 0;
    /* le shell developpe les mots puis les ecrit separes par des octets nuls */
    char *script;
    if (asprintf(&script, "%s%sfor __m in %s\ndo printf '%%s\\0' \"$__m\"\ndone", fl & WRDE_UNDEF ? "set -u\n" : "",
                 fl & WRDE_SHOWERR ? "" : "exec 2>/dev/null\n", mots) < 0) return WRDE_NOSPACE;
    int t[2];
    if (pipe(t)) { free(script); return WRDE_NOSPACE; }
    pid_t p = fork();
    if (!p) {
        dup2(t[1], 1); close(t[0]); close(t[1]);
        execl("/bin/sh", "sh", "-c", script, (char *)NULL);
        _exit(127);
    }
    close(t[1]); free(script);
    if (p < 0) { close(t[0]); return WRDE_NOSPACE; }
    char *s = NULL;
    size_t n = 0, cap = 0;
    ssize_t k;
    do {
        if (n + 512 >= cap) { char *x = realloc(s, cap = cap * 2 + 1024); if (!x) break; s = x; }
        k = read(t[0], s + n, cap - n);
        if (k > 0) n += k;
    } while (k > 0 || (k < 0 && errno == EINTR));
    close(t[0]);
    int statut = 0;
    while (waitpid(p, &statut, 0) < 0 && errno == EINTR) { }
    if (statut) { free(s); return fl & WRDE_UNDEF && !strstr(mots, "$(") ? WRDE_BADVAL : WRDE_SYNTAX; }
    size_t nb = 0, deja = fl & WRDE_APPEND ? w->we_wordc : 0;
    for (size_t i = 0; i < n; i++) nb += !s[i];
    char **v = malloc((debut + deja + nb + 1) * sizeof *v);
    if (!v) { free(s); return WRDE_NOSPACE; }
    for (size_t i = 0; i < debut; i++) v[i] = NULL;
    if (deja) memcpy(v + debut, w->we_wordv + w->we_offs, deja * sizeof *v);
    char *m = s;
    for (size_t i = 0; i < nb; i++) { v[debut + deja + i] = strdup(m); m += strlen(m) + 1; }
    v[debut + deja + nb] = NULL;
    free(s);
    if (fl & WRDE_APPEND) free(w->we_wordv);
    w->we_wordv = v; w->we_wordc = deja + nb; w->we_offs = debut;
    return 0;
}
