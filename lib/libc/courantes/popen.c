/* ---------- popen ---------- */
static struct tuyau { FILE *f; pid_t p; struct tuyau *suivant; } *tuyaux;
FILE *popen(const char *commande, const char *mode)
{
    int lit = mode[0] == 'r', p[2], cloexec = strchr(mode, 'e') != NULL;
    if (mode[0] != 'r' && mode[0] != 'w') { errno = EINVAL; return NULL; }
    struct tuyau *t = malloc(sizeof *t);
    if (!t || pipe2(p, O_CLOEXEC)) { free(t); return NULL; }
    int mien = lit ? p[0] : p[1], sien = lit ? p[1] : p[0], cible = lit ? 1 : 0;
    pid_t fils = fork();
    if (!fils) {
        /* les flux ouverts par les popen precedents ne passent pas au nouveau fils */
        for (struct tuyau *u = tuyaux; u; u = u->suivant) close(fileno(u->f));
        if (sien == cible) fcntl(sien, F_SETFD, 0); else dup2(sien, cible);
        execl("/bin/sh", "sh", "-c", "--", commande, (char *)0);
        _exit(127);
    }
    close(sien);
    if (fils < 0 || !(t->f = fdopen(mien, lit ? "r" : "w"))) { close(mien); free(t); return NULL; }
    if (!cloexec) fcntl(mien, F_SETFD, 0);
    t->p = fils; t->suivant = tuyaux; tuyaux = t;
    return t->f;
}
