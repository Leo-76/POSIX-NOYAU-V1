static void champs(const char *mot, struct liste *res)
{
    struct champ c = { { 0 }, { 0 }, 0 };
    ajoute_s(&c.t, ""); ajoute_s(&c.f, "");
    developpe(mot, &c, 0, 0);
    const char *ifs = lit_var("IFS"); if (!ifs) ifs = " \t\n";
    size_t debut = 0; int rendu = 0, ouvert = 0;
    for (size_t i = 0; i <= c.t.n; i++) {
        int d = i < c.t.n ? c.f.s[i] - 1 : 0;
        int sep = i == c.t.n || (d & COUPURE) || ((d & DECOUPE) && strchr(ifs, c.t.s[i]));
        if (!sep) { ouvert = 1; continue; }
        int blanc = i < c.t.n && !(d & COUPURE) && strchr(" \t\n", c.t.s[i]);
        if (ouvert || (i < c.t.n && !blanc && !(d & COUPURE))) { ajoute_champ(res, c.t.s + debut, c.f.s + debut, i - debut); rendu++; }
        ouvert = 0; debut = i + 1;
    }
    if (!rendu && c.vide_cite > 0) pousse(res, copie("", 0));
    free(c.t.s); free(c.f.s);
}

/* ---------- redirections ---------- */
struct sauve { int fd, copie; struct sauve *suiv; };
static int redirige(struct redir *r, struct sauve **s)
{
    for (; r; r = r->suiv) {
        if (s) {
            struct sauve *v = alloue(sizeof *v);
            v->fd = r->fd; v->copie = fcntl(r->fd, F_DUPFD, 20);
            if (v->copie >= 0) fcntl(v->copie, F_SETFD, FD_CLOEXEC);
            v->suiv = *s; *s = v;
        }
        int fd;
        if (r->type == R_DOC) {
            struct champ c = { { 0 }, { 0 }, 0 };
            ajoute_s(&c.t, "");
            if (r->cite) ajoute_s(&c.t, r->mot); else { developpe(r->mot, &c, 0, 1); }
            char nom[64]; static int no;
            snprintf(nom, sizeof nom, "/tmp/.doc%d-%d", (int)getpid(), no++);
            int e = open(nom, O_WRONLY | O_CREAT | O_TRUNC, 0600);
            if (e < 0) { perror(nom); return -1; }
            write(e, c.t.s, strlen(c.t.s)); close(e);
            fd = open(nom, O_RDONLY); unlink(nom);
            free(c.t.s); free(c.f.s);
        } else {
            char *f = simple(r->mot);
            if (r->type == R_DUP_ENTREE || r->type == R_DUP_SORTIE) {
                if (!strcmp(f, "-")) { close(r->fd); free(f); continue; }
                if (!isdigit(*f) || fcntl(atoi(f), F_GETFD) < 0) { dprintf(2, "sh: %s : descripteur incorrect\n", f); free(f); return -1; }
                dup2(atoi(f), r->fd); free(f); continue;
            }
            struct stat st;
            if (r->type == R_ECRIRE && opt_C) {         /* set -C : un fichier ordinaire existant n'est pas ecrase */
                fd = open(f, O_WRONLY | O_CREAT | O_EXCL, 0666);
                if (fd < 0 && errno == EEXIST && !stat(f, &st)) { if (!S_ISREG(st.st_mode)) fd = open(f, O_WRONLY); else errno = EEXIST; }
            } else fd = r->type == R_LIRE ? open(f, O_RDONLY) : r->type == R_LIRE_ECRIRE ? open(f, O_RDWR | O_CREAT, 0666)
               : open(f, O_WRONLY | O_CREAT | (r->type == R_AJOUTER ? O_APPEND : O_TRUNC), 0666);
            if (fd < 0) perror(f);
            free(f);
        }
        if (fd < 0) return -1;
        if (fd != r->fd) { dup2(fd, r->fd); close(fd); }
    }
    return 0;
}
