/* lance "cmd" par le shell ; entree et sortie eventuelles dans des fichiers */
static int lance(const char *cmd, const char *entree, const char *sortie)
{
    pid_t p = fork();
    if (!p) {
        signal(SIGINT, SIG_DFL);
        if (entree) { int f = open(entree, O_RDONLY); dup2(f, 0); close(f); }
        if (sortie) { int f = open(sortie, O_WRONLY | O_CREAT | O_TRUNC, 0600); dup2(f, 1); dup2(f, 2); close(f); }
        execl("/bin/sh", "sh", "-c", cmd, (char *)0);
        _exit(127);
    }
    int st = -1;
    if (p > 0) while (waitpid(p, &st, 0) < 0 && errno == EINTR) { }
    return p > 0 ? st : -1;
}
/* remplace les lignes a..b par leur passage dans la commande (b < a : insere sa sortie apres a) */
static void filtre(int a, int b, const char *cmd)
{
    char e[] = "/tmp/viXXXXXX", s[] = "/tmp/viXXXXXX";
    int fe = mkstemp(e), fs = mkstemp(s);
    if (fe < 0 || fs < 0) { refus("fichier temporaire impossible"); return; }
    if (b >= a) ecrit_fd(fe, a, b);
    close(fe); close(fs);
    photo();
    lance(cmd, e, s);
    if (b >= a) { retire_lignes(a, b - a + 1); lit_fichier(s, a); lig = a; }
    else { int avant = nb; lit_fichier(s, a + 1 > nb ? nb : a + 1); lig = a + nb - avant; }
    unlink(e); unlink(s);
    if (lig >= nb) lig = nb ? nb - 1 : 0;
    col = 0;
}
static void substitue(int a, int b, const char *p, int encore)
{
    char m[256], r[256];
    if (!encore) {
        int d = *p;
        if (!d || isalnum(d) || d == ' ') encore = 1;
        else {
            p = lit_motif(p + 1, d, m, sizeof m);
            int n = 0;
            while (*p && *p != d && n < 254) { if (*p == '\\' && p[1]) { if (p[1] != d) r[n++] = '\\'; p++; } r[n++] = *p++; }
            r[n] = 0;
            if (*p == d) p++;
            if (strcmp(r, "%")) strcpy(dernier_remplacement, r);
        }
    }
    if (encore) m[0] = 0;
    int global = 0, affiche_apres = 0;
    for (; *p; p++) { if (*p == 'g') global = 1; else if (*p == 'p') affiche_apres = 1; }
    regex_t re;
    if (compile(&re, m)) return;
    int faits = 0;
    for (int l = a; l <= b && l < nb; l++) {
        char *s = copie(T[l].s, lon(l)), *o = NULL; size_t n = 0, c = 0;
        regmatch_t g[10];
        const char *q = s; int change = 0;
        #define SORT(x) do { if (n + 2 > c) o = alloue(o, c = c * 2 + 128); o[n++] = (x); } while (0)
        while (!regexec(&re, q, 10, g, q > s ? REG_NOTBOL : 0)) {
            for (int i = 0; i < g[0].rm_so; i++) SORT(q[i]);
            for (const char *t = dernier_remplacement; *t; t++) {
                int k = -1;
                if (*t == '&') k = 0;
                else if (*t == '\\' && t[1] >= '1' && t[1] <= '9') k = *++t - '0';
                else if (*t == '\\' && t[1]) { t++; SORT(*t == 'n' || *t == 'r' ? '\n' : *t); continue; }
                if (k < 0) { SORT(*t == '\r' ? '\n' : *t); continue; }
                for (long i = g[k].rm_so; g[k].rm_so >= 0 && i < g[k].rm_eo; i++) SORT(q[i]);
            }
            change = 1; faits++;
            int vide = g[0].rm_eo == g[0].rm_so;
            q += g[0].rm_eo;
            if (vide) { if (!*q) break; SORT(*q++); }
            if (!global || !*q) break;
        }
        if (change) {
            while (*q) SORT(*q++);
            SORT(0); n--;
            photo();
            unsigned mq = T[l].marques; int ch = T[l].choisie, avant = nb;
            remplace(l, "", 0);
            insere_texte(l, 0, o, NULL, NULL);
            T[l].marques = mq; T[l].choisie = ch;
            l += nb - avant; b += nb - avant;
            lig = l; col = 0;
            if (affiche_apres) printf("%s\n", T[l].s);
        }
        #undef SORT
        free(o); free(s);
    }
    regfree(&re);
    if (!faits) refus("motif introuvable");
}
