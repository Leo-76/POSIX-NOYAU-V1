static int interne(int ac, char **av)
{
    const char *c = av[0];
    if (!strcmp(c, ":") || !strcmp(c, "true")) return 0;
    if (!strcmp(c, "false")) return 1;
    if (!strcmp(c, "cd")) {
        const char *d = ac > 1 ? av[1] : lit_var("HOME");
        int affiche = d && !strcmp(d, "-");
        if (affiche) d = lit_var("OLDPWD");
        char avant[PATH_MAX], apres[PATH_MAX];
        if (!getcwd(avant, sizeof avant)) avant[0] = 0;
        if (chdir(d && *d ? d : "/")) { perror("cd"); return 1; }
        pose_var("OLDPWD", avant, 0);
        if (getcwd(apres, sizeof apres)) { pose_var("PWD", apres, 0); if (affiche) puts(apres); }
    } else if (!strcmp(c, "pwd")) { char d[PATH_MAX]; if (!getcwd(d, sizeof d)) { perror("pwd"); return 1; } puts(d); }
    else if (!strcmp(c, "exit")) { if (interactif && !sous_shell) puts("exit"); quitte(ac > 1 ? atoi(av[1]) : statut); }
    else if (!strcmp(c, "export") || !strcmp(c, "readonly")) {
        int ro = c[0] == 'r', r = 0;
        if (ac == 1 || !strcmp(av[1], "-p")) {
            for (struct var *v = vars; v; v = v->suiv) if (ro ? v->lecture_seule : v->exportee) printf("%s %s=%s\n", c, v->nom, v->val ? v->val : "");
            return 0;
        }
        for (int i = 1; i < ac; i++) {
            char *e = strchr(av[i], '=');
            if (e) *e = 0;
            r |= pose_var(av[i], e ? e + 1 : NULL, !ro);
            if (ro) cherche_var(av[i])->lecture_seule = 1;
        }
        return r;
    } else if (!strcmp(c, "unset")) {
        if (ac > 1 && !strcmp(av[1], "-f")) { for (int i = 2; i < ac; i++) for (struct fonction **p = &fonctions; *p; p = &(*p)->suiv) if (!strcmp((*p)->nom, av[i])) { *p = (*p)->suiv; break; } }
        else for (int i = 1; i < ac; i++) if (strcmp(av[i], "-v")) retire_var(av[i]);
    } else if (!strcmp(c, "set")) {
        if (ac == 1) { for (struct var *v = vars; v; v = v->suiv) if (v->val) printf("%s=%s\n", v->nom, v->val); return 0; }
        int i = 1;
        for (; i < ac && (av[i][0] == '-' || av[i][0] == '+'); i++) {
            if (!strcmp(av[i], "--")) { i++; break; }
            int val = av[i][0] == '-';
            static const struct { char c; const char *nom; int *v; } options[] = {
                { 'e', "errexit", &opt_e }, { 'x', "xtrace", &opt_x }, { 'u', "nounset", &opt_u }, { 'f', "noglob", &opt_f },
                { 'C', "noclobber", &opt_C }, { 'a', "allexport", &opt_a }, { 'n', "noexec", &opt_n } };
            for (char *p = av[i] + 1; *p; p++) {
                int k = 0;
                if (*p == 'o') {
                    if (i + 1 >= ac) { for (k = 0; k < 7; k++) printf("%-10s %s\n", options[k].nom, *options[k].v ? "on" : "off"); continue; }
                    i++;
                    while (k < 7 && strcmp(options[k].nom, av[i])) k++;
                } else while (k < 7 && options[k].c != *p) k++;
                if (k == 7) { dprintf(2, "set: option non prise en charge\n"); return 2; }
                *options[k].v = val;
                if (*p == 'o') break;
            }
        }
        if (i < ac || (i > 1 && !strcmp(av[i - 1], "--"))) {
            struct liste l = { 0 };
            for (; i < ac; i++) pousse(&l, copie(av[i], strlen(av[i])));
            params = l.v; nparams = l.n;
        }
    } else if (!strcmp(c, "shift")) {
        int n = ac > 1 ? atoi(av[1]) : 1;
        if (n < 0 || n > nparams) return 1;
        params += n; nparams -= n;
    } else if (!strcmp(c, "return")) { retour = 1; return ac > 1 ? atoi(av[1]) : statut; }
    else if (!strcmp(c, "break") || !strcmp(c, "continue")) {
        int n = ac > 1 ? atoi(av[1]) : 1;
        if (dans_boucle) { if (n < 1) n = 1; if (n > dans_boucle) n = dans_boucle; if (c[0] == 'b') casse = n; else continue_ = n; }
    } else if (!strcmp(c, "eval")) {
        struct tampon t = { 0 }; ajoute_s(&t, "");
        for (int i = 1; i < ac; i++) { if (i > 1) ajoute(&t, ' '); ajoute_s(&t, av[i]); }
        if (!t.s[strspn(t.s, " \t\n")]) statut = 0;
        execute_texte(t.s); free(t.s);
        return statut;
    } else if (!strcmp(c, ".")) {
        if (ac < 2) return 2;
        statut = 0;
        if (execute_fichier(av[1])) { perror(av[1]); if (!interactif) quitte(127); return 127; }
        retour = 0;
        return statut;
    } else if (!strcmp(c, "exec")) { if (ac > 1) { execvp(av[1], av + 1); perror(av[1]); if (!interactif) quitte(127); return 127; } }
    else if (!strcmp(c, "echo")) {
        int i = 1, nl = 1;
        if (i < ac && !strcmp(av[i], "-n")) nl = 0, i++;
        struct tampon t = { 0 }; ajoute_s(&t, "");
        for (int k = i; k < ac; k++) { if (k > i) ajoute(&t, ' '); ajoute_s(&t, av[k]); }
        if (nl) ajoute(&t, '\n');
        int r = write(1, t.s, t.n) != (ssize_t)t.n;
        free(t.s);
        return r;
    } else if (!strcmp(c, "printf")) { return fmt_printf(ac, av); }
    else if (!strcmp(c, "test") || !strcmp(c, "[")) {
        if (c[0] == '[') { if (strcmp(av[ac - 1], "]")) { dprintf(2, "[: ] attendu\n"); return 2; } ac--; }
        int i = 1;
        if (ac == 1) return 1;
        if (ac == 2) return !*av[1];
        int r = test_expr(av, &i, ac);
        if (i != ac) { dprintf(2, "test: expression incorrecte\n"); return 2; }
        return !r;
    } else if (!strcmp(c, "read")) return lit_interne(ac, av);
    else if (!strcmp(c, "local")) {
        if (!dans_fonction) { dprintf(2, "local: hors d'une fonction\n"); return 1; }
        for (int i = 1; i < ac; i++) {
            char *e = strchr(av[i], '=');
            if (e) *e = 0;
            struct local *l = alloue(sizeof *l);
            const char *v = lit_var(av[i]);
            l->nom = copie(av[i], strlen(av[i])); l->existait = v != NULL; l->val = v ? copie(v, strlen(v)) : NULL;
            l->niveau = dans_fonction; l->suiv = locales; locales = l;
            pose_var(av[i], e ? e + 1 : "", 0);
        }
    } else if (!strcmp(c, "trap")) {
        if (ac == 1) { for (int s = 0; s < NSIG; s++) if (pieges[s]) printf("trap -- '%s' %d\n", pieges[s], s); return 0; }
        int i = 1;
        const char *action = isdigit(*av[1]) ? "-" : av[i++];
        for (; i < ac; i++) {
            int s = nombre_signal(av[i]);
            if (s < 0) { dprintf(2, "trap: %s : signal inconnu\n", av[i]); return 1; }
            free(pieges[s]);
            pieges[s] = strcmp(action, "-") ? copie(action, strlen(action)) : NULL;
            if (s) disposition(s, !pieges[s] ? (interactif && s == SIGINT ? note : SIG_DFL) : *action ? note : SIG_IGN);
        }
    } else if (!strcmp(c, "umask")) {
        if (ac > 1) umask(strtol(av[1], 0, 8));
        else { mode_t m = umask(0); umask(m); printf("%03o\n", m); }
    } else if (!strcmp(c, "jobs")) {
        ramasse();
        for (int i = 0; i < NJ; i++) if (jobs[i].pgid) printf("[%d] %s  %s\n", i + 1, jobs[i].arrete ? "suspendu" : "en cours", jobs[i].cmd);
    } else if (!strcmp(c, "fg") || !strcmp(c, "bg")) {
        struct job *j = choisit(ac > 1 ? av[1] : 0);
        if (!j) { dprintf(2, "sh: pas de travail\n"); return 1; }
        puts(j->cmd); j->arrete = 0;
        if (c[0] == 'f') { if (interactif) tcsetpgrp(0, j->pgid); kill(-j->pgid, SIGCONT); premier_plan(j); return statut; }
        kill(-j->pgid, SIGCONT);
    } else if (!strcmp(c, "wait")) {
        statut = 0;
        if (ac > 1) {
            int st; pid_t p = atoi(av[1]);
            while (waitpid(p, &st, 0) < 0) if (errno != EINTR) return 127;
            return code(st);
        }
        for (int i = 0; i < NJ; i++) if (jobs[i].pgid && !jobs[i].arrete) premier_plan(&jobs[i]);
        if (!interactif) { int st; while (wait(&st) > 0) { } }
        return statut;
    } else if (!strcmp(c, "command") || !strcmp(c, "type")) {
        int voir_ = c[0] == 't', i = 1;
        if (!voir_ && i < ac && !strcmp(av[i], "-v")) voir_ = 2, i++;
        if (!voir_) {
            if (i >= ac) return 0;
            if (est_interne(av[i])) return interne(ac - i, av + i);
            pid_t p = fork(); int st = 0;
            if (p == 0) lance_externe(av + i);
            while (waitpid(p, &st, 0) < 0 && errno == EINTR) { }
            return code(st);
        }
        int r = 0;
        for (; i < ac; i++) {
            char chemin[PATH_MAX] = ""; int trouve = 0;
            if (est_interne(av[i]) || cherche_fonction(av[i])) { if (voir_ == 2) puts(av[i]); else printf("%s : %s\n", av[i], est_interne(av[i]) ? "commande interne" : "fonction"); continue; }
            const char *p = lit_var("PATH"); if (!p) p = "/bin";
            while (*p && !trouve) {
                int k = 0;
                while (*p && *p != ':' && k < PATH_MAX - 2) chemin[k++] = *p++;
                if (*p == ':') p++;
                snprintf(chemin + k, sizeof chemin - k, "/%s", av[i]);
                trouve = !access(chemin, X_OK);
            }
            if (!trouve) { r = 1; if (voir_ != 2) dprintf(2, "%s : introuvable\n", av[i]); }
            else if (voir_ == 2) puts(chemin); else printf("%s est %s\n", av[i], chemin);
        }
        return r;
    } else if (!strcmp(c, "getopts")) return lit_options(ac, av);
    else if (!strcmp(c, "times")) {
        struct tms t; times(&t);
        clock_t v[4] = { t.tms_utime, t.tms_stime, t.tms_cutime, t.tms_cstime };
        for (int i = 0; i < 4; i++) printf("%ldm%ld.%02lds%c", v[i] / 6000, v[i] / 100 % 60, v[i] % 100, i & 1 ? '\n' : ' ');
    } else if (!strcmp(c, "alias")) {
        int r = 0;
        if (ac == 1) for (struct alias *a = aliases; a; a = a->suiv) printf("alias %s='%s'\n", a->nom, a->val);
        for (int i = 1; i < ac; i++) {
            char *e = strchr(av[i], '=');
            if (e) *e = 0;
            struct alias *a = cherche_alias(av[i]);
            if (!e) { if (a) printf("alias %s='%s'\n", a->nom, a->val); else dprintf(2, "alias: %s introuvable\n", av[i]), r = 1; continue; }
            if (!a) { a = alloue(sizeof *a); a->nom = copie(av[i], strlen(av[i])); a->suiv = aliases; aliases = a; }
            a->val = copie(e + 1, strlen(e + 1));
        }
        return r;
    } else if (!strcmp(c, "unalias")) {
        int r = 0;
        if (ac > 1 && !strcmp(av[1], "-a")) aliases = NULL;
        else for (int i = 1; i < ac; i++) {
            struct alias **p = &aliases;
            while (*p && strcmp((*p)->nom, av[i])) p = &(*p)->suiv;
            if (*p) *p = (*p)->suiv; else dprintf(2, "unalias: %s introuvable\n", av[i]), r = 1;
        }
        return r;
    } else if (!strcmp(c, "ulimit")) return fait_ulimit(ac, av);
    else if (!strcmp(c, "hash")) return fait_hash(ac, av);
    else if (!strcmp(c, "fc")) return fait_fc(ac, av);
    else if (!strcmp(c, "history")) { for (int i = 0; i < nhist; i++) printf("%4d  %s\n", i + 1, hist[i]); }
    return 0;
}
