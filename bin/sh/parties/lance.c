static int est_externe(struct noeud *n)
{
    if (n->type != N_CMD) return 0;
    int k = 0;
    while (k < n->mots.n && affectation(n->mots.v[k])) k++;
    if (k == n->mots.n) return 0;
    const char *m = n->mots.v[k];
    if (strchr("$`\"'\\", *m)) { struct liste l = { 0 }; champs(m, &l); return l.n && !est_interne(l.v[0]) && !cherche_fonction(l.v[0]); }
    return !est_interne(m) && !cherche_fonction(m);
}
/* lance un travail : chaque element du tube dans son processus */
static void lance(struct noeud *n, int fond)
{
    struct noeud *elem[16]; int ne = 0;
    for (struct noeud *p = n; ne < 16; p = p->b) { if (p->type == N_TUBE) elem[ne++] = p->a; else { elem[ne++] = p; break; } }
    struct job *j = job_libre();
    if (!j) { dprintf(2, "sh: trop de travaux\n"); statut = 1; return; }
    struct tampon t = { 0 }; ajoute_s(&t, ""); decrit(n, &t);
    snprintf(j->cmd, sizeof j->cmd, "%s", t.s); free(t.s);
    j->pgid = 0; j->vivants = 0; j->arrete = 0; j->statut = 0; j->n = 0; j->proprio = getpid(); j->groupe = opt_m;
    int entree = -1; pid_t ids[16];
    for (int c = 0; c < ne; c++) {
        int tu[2] = { -1, -1 };
        if (c < ne - 1 && pipe(tu)) { perror("pipe"); break; }
        pid_t p = fork();
        if (p < 0) { perror("fork"); if (tu[0] >= 0) { close(tu[0]); close(tu[1]); } break; }
        if (p == 0) {
            if (opt_m) setpgid(0, j->pgid);
            if (interactif) {
                if (!fond && opt_m) tcsetpgrp(0, getpgrp());
                disposition(SIGINT, SIG_DFL); disposition(SIGQUIT, SIG_DFL); disposition(SIGTSTP, SIG_DFL);
                disposition(SIGTTIN, SIG_DFL); disposition(SIGTTOU, SIG_DFL);
                interactif = 0;
                opt_m = 0;
            } else if (fond && !opt_m) { disposition(SIGINT, SIG_IGN); disposition(SIGQUIT, SIG_IGN); }
            if (entree >= 0) { dup2(entree, 0); close(entree); }
            if (tu[1] >= 0) { close(tu[0]); dup2(tu[1], 1); close(tu[1]); }
            fils();
            for (int i = 0; i < NJ; i++) jobs[i].pgid = 0;
            if (elem[c]->type == N_CMD) commande_simple(elem[c], 1);
            else if (elem[c]->type == N_SOUS) { if (!redirige(elem[c]->redirs, 0)) execute(elem[c]->a); else statut = 1; }
            else execute(elem[c]);
            quitte(statut);
        }
        if (!j->pgid) j->pgid = opt_m || fond ? p : getpgrp();
        if (opt_m) setpgid(p, j->pgid);
        ids[j->vivants++] = p; j->ids[j->n++] = p; j->dernier = p;
        if (entree >= 0) close(entree);
        if (tu[1] >= 0) close(tu[1]);
        entree = tu[0];
    }
    if (entree >= 0) close(entree);
    if (!j->vivants) { j->pgid = 0; statut = 1; return; }
    if (fond) {
        dernier_fond = j->dernier; statut = 0;
        if (interactif) printf("[%d] %d\n", (int)(j - jobs) + 1, j->dernier);
    } else if (interactif || opt_m) premier_plan(j);
    else {
        for (int i = 0; i < j->vivants; i++) {
            int st; pid_t p;
            while ((p = waitpid(ids[i], &st, 0)) < 0 && errno == EINTR) verifie_pieges();
            if (p == j->dernier) statut = code(st);
        }
        j->pgid = 0;
    }
}
