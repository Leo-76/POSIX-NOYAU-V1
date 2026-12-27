struct group *getgrent(void)
{
    static struct group g; static char l[256]; static char *membres[NGROUPS_MAX + 1]; char *c[4];
    if (!fgr && !(fgr = fopen("/etc/group", "r"))) return NULL;
    while (fgets(l, sizeof l, fgr)) if (champs(l, c, 4) == 4) {
        int n = 0;
        for (char *m = c[3]; *m && n < NGROUPS_MAX;) { membres[n++] = m; m += strcspn(m, ","); if (*m) *m++ = 0; }
        membres[n] = NULL;
        g = (struct group){ c[0], c[1], atoi(c[2]), membres };
        return &g;
    }
    return NULL;
}
