int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    shell_pid = shell_pgid = getpid();
    for (int i = 0; environ[i]; i++) {
        char *e = strchr(environ[i], '=');
        if (!e) continue;
        char *nom = copie(environ[i], e - environ[i]);
        struct var *v = alloue(sizeof *v);
        v->nom = nom; v->val = copie(e + 1, strlen(e + 1)); v->exportee = 1; v->suiv = vars; vars = v;
    }
    if (argc > 0 && argv[0]) nom0 = argv[0];
    params = argv + 1; nparams = 0;
    int i = 1;
    const char *commandes = NULL;
    int avec_c = 0;
    for (; i < argc && argv[i][0] == '-' && argv[i][1]; i++) {
        if (!strcmp(argv[i], "--")) { i++; break; }
        for (char *p = argv[i] + 1; *p; p++) { if (*p == 'c') avec_c = 1; else if (*p == 'e') opt_e = 1; else if (*p == 'x') opt_x = 1; else if (*p == 'u') opt_u = 1; else if (*p == 'C') opt_C = 1; else if (*p == 'n') opt_n = 1; else if (*p == 'f') opt_f = 1; else if (*p == 'a') opt_a = 1; else if (*p == 'b') opt_b = 1; else if (*p == 'h') opt_h = 1; else if (*p == 'm') opt_m = 1; }
    }
    if (avec_c && i < argc) commandes = argv[i++];      /* -c peut etre groupe : sh -ec "..." */
    if (opt_b) disposition(SIGCHLD, note);
    if (commandes) {
        if (i < argc) { nom0 = argv[i++]; params = argv + i; nparams = argc - i; }
        execute_texte(commandes);
        quitte(statut);
    }
    if (i < argc) {
        nom0 = argv[i]; params = argv + i + 1; nparams = argc - i - 1;
        if (execute_fichier(argv[i])) { perror(argv[i]); return 127; }
        quitte(statut);
    }
    interactif = isatty(0);
    if (interactif) {
        opt_m = 1;
        disposition(SIGINT, note); disposition(SIGQUIT, SIG_IGN); disposition(SIGTSTP, SIG_IGN);
        disposition(SIGTTIN, SIG_IGN); disposition(SIGTTOU, SIG_IGN);
        setpgid(0, 0); shell_pgid = getpgrp(); tcsetpgrp(0, shell_pgid);
    }
    struct entree e; memset(&e, 0, sizeof e);
    e.fd = 0;
    for (;;) {
        struct noeud *n;
        ramasse();
        verifie_pieges();
        recu[SIGINT] = 0; casse = continue_ = retour = 0;
        if (!analyse_ligne(&e, &n)) {
            if (e.erreur) { e.fini = 0; e.pos = e.l.n; e.avance = 0; write(1, "", 0); continue; }
            break;
        }
        execute(n);
        if (e.erreur && !interactif) quitte(2);
    }
    if (interactif) puts("exit");
    quitte(statut);
}
