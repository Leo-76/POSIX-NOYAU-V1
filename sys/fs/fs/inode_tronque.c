void inode_tronque(struct inode *ip, u64 taille)
{
    if (taille < ip->size) {
        if (ip->pages) {
            u64 premier = (taille + PAGE - 1) / PAGE;
            for (u64 g = premier / 512; g < 512; g++) {
                u64 *index = (u64 *)ip->pages[g];
                if (!index) continue;
                for (u64 n = g == premier / 512 ? premier % 512 : 0; n < 512; n++)
                    if (index[n]) { page_free((void *)index[n]); index[n] = 0; }
                if (g > premier / 512 || !(premier % 512)) { page_free(index); ip->pages[g] = 0; }
            }
        }
        if (ip->disque) disque_tronque(ip, taille);
        u8 *p = taille % PAGE ? page_de(ip, taille / PAGE, 0) : NULL;
        if (p) { memset(p + taille % PAGE, 0, PAGE - taille % PAGE); if (ip->disque) disque_ecrit(ip, taille / PAGE, p); }
    }
    ip->size = taille; ip->mtime = ip->ctime = maintenant();
    disque_inode(ip);
    if (ip->nlink && !S_ISDIR(ip->mode)) inotify_note(ip, IN_MODIFY, "");
}
