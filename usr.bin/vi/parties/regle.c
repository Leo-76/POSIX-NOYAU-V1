static void regle(const char *p)
{
    static const struct { const char *l, *c; int *v, nombre; } opts[] = {
        { "autoindent", "ai", &o_ai, 0 }, { "ignorecase", "ic", &o_ic, 0 }, { "list", "list", &o_list, 0 }, { "number", "nu", &o_nu, 0 },
        { "showmode", "smd", &o_smd, 0 }, { "wrapscan", "ws", &o_ws, 0 }, { "shiftwidth", "sw", &o_sw, 1 }, { "tabstop", "ts", &o_ts, 1 },
    };
    char mot[64];
    int tout = !*p || !strcmp(p, "all");
    if (tout) {
        char s[256]; int n = 0;
        for (unsigned i = 0; i < 8; i++) n += opts[i].nombre ? snprintf(s + n, sizeof s - n, "%s=%d ", opts[i].l, *opts[i].v) : snprintf(s + n, sizeof s - n, "%s%s ", *opts[i].v ? "" : "no", opts[i].l);
        dit("%s", s);
        return;
    }
    while (*p) {
        int n = 0;
        while (*p == ' ') p++;
        while (*p && *p != ' ' && n < 63) mot[n++] = *p++;
        mot[n] = 0;
        if (!n) break;
        char *egal = strchr(mot, '='), *nom = mot;
        int non = 0, question = n && mot[n - 1] == '?';
        if (egal) *egal = 0;
        if (question) mot[n - 1] = 0;
        unsigned i = 0;
        for (;; nom = mot + 2, non = 1) {
            for (i = 0; i < 8 && strcmp(nom, opts[i].l) && strcmp(nom, opts[i].c); i++) { }
            if (i < 8 || non || strncmp(nom, "no", 2)) break;
        }
        if (i == 8) { erreur_cmd = 1; dit("option inconnue : %s", mot); return; }
        if (question || (opts[i].nombre && !egal)) dit(opts[i].nombre ? "%s=%d" : *opts[i].v ? "%s" : "no%s", opts[i].l, *opts[i].v);
        else if (opts[i].nombre) { int v = atoi(egal + 1); if (v > 0 && v <= 64) *opts[i].v = v; else refus("valeur incorrecte"); }
        else *opts[i].v = !non;
    }
}
