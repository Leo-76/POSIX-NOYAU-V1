/* ---------- wordexp ---------- */
/* caracteres interdits hors des guillemets, et presence d'une substitution de commande */
static int examine(const char *s, int sans_cmd)
{
    int q = 0, prof = 0;
    for (; *s; s++) {
        if (q == '\'') { if (*s == '\'') q = 0; continue; }
        if (*s == '\\') { if (s[1]) s++; continue; }
        if (sans_cmd && (*s == '`' || (*s == '$' && s[1] == '(' && s[2] != '('))) return WRDE_CMDSUB;
        if (*s == '"') { q = q ? 0 : '"'; continue; }
        if (*s == '\'' && !q) { q = '\''; continue; }
        if (*s == '$' && (s[1] == '(' || s[1] == '{')) { prof++; s++; continue; }
        if (prof && (*s == '(' || *s == '{')) { prof++; continue; }
        if (prof && (*s == ')' || *s == '}')) { prof--; continue; }
        if (!q && !prof && strchr("\n|&;<>(){}", *s)) return WRDE_BADCHAR;
    }
    return q ? WRDE_SYNTAX : 0;
}
void wordfree(wordexp_t *w)
{
    if (!w->we_wordv) return;
    for (size_t i = 0; i < w->we_wordc; i++) free(w->we_wordv[w->we_offs + i]);
    free(w->we_wordv);
    w->we_wordv = NULL; w->we_wordc = 0;
}
