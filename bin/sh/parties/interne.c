static const char *nom_signal(int s)
{
    static char t[12];
    static const char *const noms[] = { "EXIT", "HUP", "INT", "QUIT", "ILL", "TRAP", "ABRT", "BUS", "FPE", "KILL", "USR1", "SEGV", "USR2", "PIPE", "ALRM", "TERM" };
    if (s < 16) return noms[s];
    if (s == SIGCHLD) return "CHLD";
    if (s == SIGCONT) return "CONT";
    if (s == SIGSTOP) return "STOP";
    if (s == SIGTSTP) return "TSTP";
    snprintf(t, sizeof t, "%d", s);
    return t;
}
static int mot_reserve(const char *m)
{
    static const char *const r[] = { "if", "then", "else", "elif", "fi", "do", "done", "case", "esac", "while", "until", "for", "in", "{", "}", "!" };
    for (int i = 0; i < 16; i++) if (!strcmp(m, r[i])) return 1;
    return 0;
}
static int interne(int ac, char **av)
{
    const char *c = av[0];
    if (!strcmp(c, ":") || !strcmp(c, "true")) return 0;
    if (!strcmp(c, "false")) return 1;
    if (!strcmp(c, "cd") || !strcmp(c, "pwd")) {
        int physique = 0, i = 1;
        for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
            if (!strcmp(av[i], "--")) { i++; break; }
            for (char *o = av[i] + 1; *o; o++) {
                if (*o == 'P') physique = 1; else if (*o == 'L') physique = 0;
                else if (*o != 'e') { dprintf(2, "%s: option inconnue\n", c); return 2; }
            }
        }
        const char *p = lit_var("PWD");
        int sur = p && *p == '/' && meme_repertoire(p, ".");     /* $PWD dit bien ou l'on est */
        char avant[PATH_MAX], apres[PATH_MAX];
        if (sur && !physique) snprintf(avant, sizeof avant, "%s", p);
        else if (!getcwd(avant, sizeof avant)) avant[0] = 0;
        if (*c == 'p') {
            if (!*avant) { perror("pwd"); return 1; }
            puts(avant);
            return 0;
        }
        const char *d = i < ac ? av[i] : lit_var("HOME");
        int affiche = d && !strcmp(d, "-");
        if (affiche) d = lit_var("OLDPWD");
        if (!d || !*d) d = "/";
        char cherche[PATH_MAX];
        const char *chemins = lit_var("CDPATH");
        if (chemins && *d != '/' && strcmp(d, ".") && strcmp(d, "..") && strncmp(d, "./", 2) && strncmp(d, "../", 3))
            for (const char *q = chemins;; q++) {
                int l = strcspn(q, ":");
                struct stat st;
                snprintf(cherche, sizeof cherche, "%.*s%s%s", l, q, l ? "/" : "./", d);
                if (!stat(cherche, &st) && S_ISDIR(st.st_mode)) { d = cherche; affiche |= l != 0; break; }
                q += l;
                if (!*q) break;
            }
        if (!physique && *avant && chemin_logique(avant, d, apres, sizeof apres) && !chdir(apres)) { }
        else if (chdir(d)) { perror("cd"); return 1; }
        else if (!getcwd(apres, sizeof apres)) apres[0] = 0;
        pose_var("OLDPWD", avant, 0);
        if (*apres) { pose_var("PWD", apres, 1); if (affiche) puts(apres); }
    }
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
                { 'C', "noclobber", &opt_C }, { 'a', "allexport", &opt_a }, { 'n', "noexec", &opt_n }, { 'b', "notify", &opt_b },
                { 'h', "hashall", &opt_h }, { 'm', "monitor", &opt_m } };
            enum { NO = sizeof options / sizeof *options };
            for (char *p = av[i] + 1; *p; p++) {
                int k = 0;
                if (*p == 'o') {
                    if (i + 1 >= ac) {
                        for (k = 0; k < NO; k++)
                            if (val) printf("%-10s %s\n", options[k].nom, *options[k].v ? "on" : "off");
                            else printf("set %co %s\n", *options[k].v ? '-' : '+', options[k].nom);
                        continue;
                    }
                    i++;
                    while (k < NO && strcmp(options[k].nom, av[i])) k++;
                } else while (k < NO && options[k].c != *p) k++;
                if (k == NO) { dprintf(2, "set: option non prise en charge\n"); return 2; }
                *options[k].v = val;
                if (options[k].v == &opt_b || options[k].v == &opt_m) disposition(SIGCHLD, opt_b && opt_m ? note : pieges[SIGCHLD] ? note : SIG_DFL);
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
        if (ac == 1) { for (int s = 0; s < NSIG; s++) if (pieges[s]) printf("trap -- '%s' %s\n", pieges[s], nom_signal(s)); return 0; }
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
        mode_t m = umask(0); umask(m);
        int symbolique = ac > 1 && !strcmp(av[1], "-S"), i = 1 + symbolique;
        if (i >= ac) {
            if (!symbolique) printf("%04o\n", m);
            else for (int k = 0; k < 3; k++) {
                int d = ~m >> (6 - 3 * k) & 7;
                printf("%c=%s%s%s%s", "ugo"[k], d & 4 ? "r" : "", d & 2 ? "w" : "", d & 1 ? "x" : "", k < 2 ? "," : "\n");
            }
        } else if (isdigit(*av[i])) umask(strtol(av[i], 0, 8));
        else {                                  /* symbolique : porte sur les droits laisses */
            int droits = ~m & 0777;
            for (const char *p = av[i];;) {
                int qui = 0;
                for (; *p && strchr("ugoa", *p); p++) qui |= *p == 'u' ? 0700 : *p == 'g' ? 070 : *p == 'o' ? 7 : 0777;
                if (!qui) qui = 0777;
                if (!*p || !strchr("+-=", *p)) { dprintf(2, "sh: umask : mode invalide\n"); return 1; }
                char op = *p++; int d = 0;
                for (; *p && strchr("rwx", *p); p++) d |= *p == 'r' ? 0444 : *p == 'w' ? 0222 : 0111;
                if (op == '+') droits |= d & qui; else if (op == '-') droits &= ~(d & qui); else droits = (droits & ~qui) | (d & qui);
                if (!*p) break;
                if (*p++ != ',') { dprintf(2, "sh: umask : mode invalide\n"); return 1; }
            }
            umask(~droits & 0777);
        }
    } else if (!strcmp(c, "jobs")) {
        ramasse();
        int forme = 0;                  /* -p : les groupes seuls ; -l : avec le groupe */
        for (int k = 1; k < ac && av[k][0] == '-' && av[k][1] && strcmp(av[k], "--"); k++) {
            if (strcmp(av[k], "-p") && strcmp(av[k], "-l")) { dprintf(2, "usage: jobs [-l|-p]\n"); return 2; }
            forme = av[k][1];
        }
        for (int i = 0; i < NJ; i++) if (jobs[i].pgid) {
            if (forme == 'p') { printf("%d\n", (int)jobs[i].pgid); continue; }
            printf("[%d] ", i + 1);
            if (forme == 'l') printf("%d ", (int)jobs[i].pgid);
            printf("%s  %s\n", jobs[i].arrete ? "suspendu" : "en cours", jobs[i].cmd);
        }
    } else if (!strcmp(c, "fg") || !strcmp(c, "bg")) {
        struct job *j = choisit(ac > 1 ? av[1] : 0);
        if (!j) { dprintf(2, "sh: pas de travail\n"); return 1; }
        puts(j->cmd); j->arrete = 0;
        if (!j->groupe) { dprintf(2, "sh: travail lance sans controle des travaux (set -m)\n"); return 1; }
        if (c[0] == 'f') { if (interactif) tcsetpgrp(0, j->pgid); kill(-j->pgid, SIGCONT); premier_plan(j); return statut; }
        kill(-j->pgid, SIGCONT);
    } else if (!strcmp(c, "wait")) {
        statut = 0;
        if (ac > 1) {
            int r = 0;
            for (int k = 1; k < ac; k++) {
                struct job *j = *av[k] == '%' ? choisit(av[k]) : NULL;
                r = *av[k] == '%' && !j ? 127 : attend_pid(j ? j->dernier : atoi(av[k]));
            }
            return r;                   /* celui du dernier */
        }
        for (int i = 0; i < NJ; i++) if (jobs[i].pgid && !jobs[i].arrete && jobs[i].proprio == getpid()) premier_plan(&jobs[i]);
        if (!interactif) { int st; while (wait(&st) > 0) { } }
        statut = 0;
        return statut;
    } else if (!strcmp(c, "command") || !strcmp(c, "type")) {
        int voir_ = c[0] == 't', i = 1;
        int sur = 0, long_ = 0;          /* -p : chemin des utilitaires standard ; -V : comme type */
        for (; !voir_ && i < ac && av[i][0] == '-' && av[i][1]; i++) {
            if (!strcmp(av[i], "--")) { i++; break; }
            for (char *o = av[i] + 1; *o; o++) {
                if (*o == 'p') sur = 1; else if (*o == 'v') long_ = 2; else if (*o == 'V') long_ = 1;
                else { dprintf(2, "usage: command [-p] [-v|-V] commande [argument...]\n"); return 2; }
            }
        }
        if (long_) voir_ = long_;
        if (!voir_) {
            if (i >= ac) return 0;
            if (est_interne(av[i])) return interne(ac - i, av + i);
            pid_t p = fork(); int st = 0;
            if (p == 0) { if (sur) pose_var("PATH", "/bin", 1); lance_externe(av + i); }
            while (waitpid(p, &st, 0) < 0 && errno == EINTR) { }
            return code(st);
        }
        int r = 0;
        for (; i < ac; i++) {
            char chemin[PATH_MAX] = ""; int trouve = 0;
            if (mot_reserve(av[i])) { if (voir_ == 2) puts(av[i]); else printf("%s : mot reserve\n", av[i]); continue; }
            if (est_interne(av[i]) || cherche_fonction(av[i])) { if (voir_ == 2) puts(av[i]); else printf("%s : %s\n", av[i], est_interne(av[i]) ? "commande interne" : "fonction"); continue; }
            const char *p = sur ? "/bin" : lit_var("PATH"); if (!p) p = "/bin";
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
