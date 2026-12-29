/* pose les groupes supplementaires d'un compte (root) */
int initgroups(const char *nom, gid_t base)
{
    gid_t g[NGROUPS_MAX];
    int n = NGROUPS_MAX;
    getgrouplist(nom, base, g, &n);
    return setgroups(n < NGROUPS_MAX ? n : NGROUPS_MAX, g);
}
