/* les groupes d'un compte : son groupe principal puis ceux de /etc/group qui le citent */
int getgrouplist(const char *nom, gid_t base, gid_t *g, int *n)
{
    int max = *n, k = 0;
    if (k < max) g[k] = base;
    k++;
    struct group *gr;
    setgrent();
    while ((gr = getgrent())) {
        if (gr->gr_gid == base) continue;
        for (char **m = gr->gr_mem; *m; m++) if (!strcmp(*m, nom)) {
            if (k < max) g[k] = gr->gr_gid;
            k++;
            break;
        }
    }
    endgrent();
    *n = k;
    return k <= max ? k : -1;
}
