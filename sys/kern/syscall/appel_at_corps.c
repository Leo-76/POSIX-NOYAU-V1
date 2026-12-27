static long appel_at_corps(struct cadre *c)
{
    struct cadre d = *c; long r; struct inode *ip;
    u64 a = c->rdi, b = c->rsi, e = c->rdx, f = c->r10, g = c->r8;
    /* le chemin relatif au repertoire courant : l'appel ordinaire fait le reste */
#define ORDINAIRE(numero, x, y, z) (d.rax = (numero), d.rdi = (x), d.rsi = (y), d.rdx = (z), appel(&d))
#define DEPART(k, dfd, chem) do { if ((r = depart_de(dfd, chem, &cur->at_base[k]))) return r; } while (0)
    switch (c->rax) {
    case SYS_openat: DEPART(0, a, b); return ORDINAIRE(SYS_open, b, e, f);
    case SYS_mkdirat: DEPART(0, a, b); return ORDINAIRE(SYS_mkdir, b, e, 0);
    case SYS_mknodat: DEPART(0, a, b); return ORDINAIRE(SYS_mknod, b, e, f);
    case SYS_fstatat:
        if (f & ~(u64)AT_SYMLINK_NOFOLLOW) return -EINVAL;
        DEPART(0, a, b); return ORDINAIRE(f ? SYS_lstat : SYS_stat, b, e, 0);
    case SYS_unlinkat:
        if (e & ~(u64)AT_REMOVEDIR) return -EINVAL;
        DEPART(0, a, b); return ORDINAIRE(e ? SYS_rmdir : SYS_unlink, b, 0, 0);
    case SYS_readlinkat: DEPART(0, a, b); return ORDINAIRE(SYS_readlink, b, e, f);
    case SYS_symlinkat: {
        DEPART(0, b, e);
        CHEMIN(cible_, a);                  /* le contenu du lien n'est pas resolu : */
        cur->at_n = 0;                      /* la premiere base vaut pour le chemin qui suit */
        CHEMIN(p, e);
        return fs_symlink(cible_, p);
    }
    case SYS_renameat: DEPART(0, a, b); DEPART(1, e, f); return ORDINAIRE(SYS_rename, b, f, 0);
    case SYS_linkat: {
        if (g & ~(u64)AT_SYMLINK_FOLLOW) return -EINVAL;
        DEPART(0, a, b); DEPART(1, e, f);
        CHEMIN(p, b); CHEMIN(q, f);
        char suivi[PATH_MAX];
        if (g && (r = fs_suit_final(p, suivi))) return r;
        return fs_link(g ? suivi : p, q);
    }
    case SYS_fchownat:
        if (g & ~(u64)AT_SYMLINK_NOFOLLOW) return -EINVAL;
        DEPART(0, a, b); return ORDINAIRE(g ? SYS_lchown : SYS_chown, b, e, f);
    case SYS_fchmodat: {
        if (f & ~(u64)AT_SYMLINK_NOFOLLOW) return -EINVAL;
        DEPART(0, a, b);
        if (f) {
            CHEMIN(p, b);
            if ((r = lnamei(p, &ip))) return r;
            if (S_ISLNK(ip->mode)) return -ENOTSUP;
            cur->at_n = 0;
        }
        return ORDINAIRE(SYS_chmod, b, e, 0);
    }
    case SYS_faccessat:
        if (f & ~(u64)AT_EACCESS) return -EINVAL;
        DEPART(0, a, b);
        if (!f) return ORDINAIRE(SYS_access, b, e, 0);
        {
            CHEMIN(p, b);
            if (e & ~7ull) return -EINVAL;
            if ((r = namei(p, &ip))) return r;
            return e ? permission(ip, (int)e) : 0;
        }
    case SYS_utimensat: if (b) DEPART(0, a, b); return changes_de_temps(c);
    }
    return -ENOSYS;
#undef ORDINAIRE
#undef DEPART
}
