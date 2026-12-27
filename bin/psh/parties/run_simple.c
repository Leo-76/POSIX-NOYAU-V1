static void exec_externe(char **a)
{
    char **env = fabrique_env();
    if (strchr(a[0], '/')) execve(a[0], a, env);
    else {
        const char *path = get_var("PATH"); if (!path) path = "/usr/bin:/bin";
        char *cp = strdup(path), *sv = NULL; int vu_eacces = 0;
        for (char *d = strtok_r(cp, ":", &sv); d; d = strtok_r(NULL, ":", &sv)) {
            char chem[4096]; snprintf(chem, sizeof chem, "%s/%s", *d ? d : ".", a[0]);
            execve(chem, a, env); if (errno == EACCES) vu_eacces = 1;
        }
        if (vu_eacces) { fprintf(stderr, "psh: %s: permission refusee\n", a[0]); _exit(126); }
    }
    if (errno == ENOEXEC) { /* script sans #! : on le passe a psh */
        char *nargv[3] = { nom_shell, a[0], NULL }; (void)nargv; }
    fprintf(stderr, "psh: %s: %s\n", a[0], errno == ENOENT ? "commande introuvable" : strerror(errno)); _exit(errno == ENOENT ? 127 : 126);
}

static void signaux_defaut(void) { signal(SIGINT, SIG_DFL); signal(SIGQUIT, SIG_DFL); signal(SIGTSTP, SIG_DFL); }
static int run_fonction(struct fonc *f, char **a, int n);

static int run_simple(struct node *nd, int dans_enfant)
{
    char **mots = NULL; int n = 0;
    for (int i = 0; i < nd->nmots; i++) n = expanse_mot(nd->mots[i], &mots, n);
    if (n == 0) {                                  /* seulement des affectations / redirections */
        int sv[16][2], ns = 0; if (applique_redirs(nd->redirs, sv, &ns) < 0) { restaure(sv, ns); return 1; }
        for (int i = 0; i < nd->nassign; i++) { char *eq = strchr(nd->assign[i], '='); char *nom = strndup(nd->assign[i], (size_t)(eq - nd->assign[i])); char *v = expanse_texte(eq + 1); set_var(nom, v); free(nom); free(v); }
        restaure(sv, ns); return 0;
    }
    struct fonc *fn = NULL; for (struct fonc *f = fonctions; f; f = f->suiv) if (!strcmp(f->nom, mots[0])) fn = f;
    if (fn || est_builtin(mots[0])) {
        /* affectations temporaires visibles seulement pendant l'appel : on les applique puis on restaure */
        char **ancien = calloc((size_t)nd->nassign + 1, sizeof *ancien); char **noms = calloc((size_t)nd->nassign + 1, sizeof *noms);
        for (int i = 0; i < nd->nassign; i++) { char *eq = strchr(nd->assign[i], '='); noms[i] = strndup(nd->assign[i], (size_t)(eq - nd->assign[i])); char *o = get_var(noms[i]); ancien[i] = o ? strdup(o) : NULL; char *v = expanse_texte(eq + 1); set_var(noms[i], v); free(v); }
        int sv[16][2], ns = 0, st;
        if (applique_redirs(nd->redirs, sv, &ns) < 0) st = 1;
        else st = fn ? run_fonction(fn, mots, n) : builtin(mots, n);
        fflush(stdout); restaure(sv, ns);
        for (int i = 0; i < nd->nassign; i++) { if (ancien[i]) set_var(noms[i], ancien[i]); else unset_var(noms[i]); }
        return st;
    }
    fflush(stdout);
    pid_t p = dans_enfant ? 0 : fork();
    if (p < 0) { perror("psh: fork"); return 1; }
    if (p == 0) {
        if (!dans_enfant && interactif) signaux_defaut();
        for (int i = 0; i < nd->nassign; i++) { char *eq = strchr(nd->assign[i], '='); char *nom = strndup(nd->assign[i], (size_t)(eq - nd->assign[i])); char *v = expanse_texte(eq + 1); set_var(nom, v); exporte_var(nom); free(nom); free(v); }
        if (applique_redirs(nd->redirs, NULL, NULL) < 0) _exit(1);
        signaux_defaut(); exec_externe(mots); _exit(127);
    }
    int st; while (waitpid(p, &st, 0) < 0 && errno == EINTR) ;
    int d = decode(st); if (WIFSIGNALED(st) && interactif && WTERMSIG(st) == SIGINT) putchar('\n');
    return d;
}
