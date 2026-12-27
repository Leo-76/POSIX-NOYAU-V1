/* ---------- ressources : les limites sont celles, fixes, du noyau ---------- */
int getrlimit(int r, struct rlimit *l)
{
    rlim_t v;
    switch (r) {
    case RLIMIT_CORE: v = 0; break;                                  /* aucun fichier core */
    case RLIMIT_CPU: case RLIMIT_DATA: case RLIMIT_AS: v = RLIM_INFINITY; break;
    case RLIMIT_FSIZE: {
        struct noyau_limite n;
        if (syscall(SYS_getrlimit, (long)&n, 0, 0)) return -1;
        l->rlim_cur = n.cur; l->rlim_max = n.max;
        return 0;
    }
    case RLIMIT_NOFILE: v = OPEN_MAX; break;
    case RLIMIT_STACK: v = 128 * 1024; break;
    default: EN_ERREUR(EINVAL);
    }
    l->rlim_cur = l->rlim_max = v;
    return 0;
}
