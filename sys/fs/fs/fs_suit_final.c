/* pour open(O_CREAT) : un lien final qui ne mene nulle part designe le fichier a creer */
int fs_suit_final(const char *p, char *res)
{
    u64 n = strlen(p);
    if (n >= PATH_MAX) return -ENAMETOOLONG;
    memcpy(res, p, n + 1);
    if (cur) for (int k = 0; k < 2; k++) if (cur->at_chemin[k] == p) cur->at_chemin[k] = res;   /* meme point de depart */
    for (int k = 0; k <= SYMLOOP_MAX; k++) {
        struct inode *ip;
        if (lnamei(res, &ip) || !S_ISLNK(ip->mode)) return 0;
        u64 base = strlen(res), l = ip->size;
        while (base && res[base - 1] != '/') base--;
        char t[PATH_MAX];
        if (l >= PATH_MAX) return -ENAMETOOLONG;
        inode_lit(ip, t, 0, l); t[l] = 0;
        if (*t == '/') base = 0;
        if (base + l >= PATH_MAX) return -ENAMETOOLONG;
        memcpy(res + base, t, l + 1);
    }
    return -ELOOP;
}
