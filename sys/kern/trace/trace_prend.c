/* avant l'appel : execve remplace la memoire ou se trouve le chemin */
void trace_prend(struct trace_appel *t, const struct cadre *c)
{
    t->num = c->rax; t->a = c->rdi; t->b = c->rsi; t->c = c->rdx; t->chemin[0] = 0;
    u64 p = 0;
    switch (t->num) {
    case SYS_open: case SYS_stat: case SYS_lstat: case SYS_access: case SYS_execve: case SYS_chdir:
    case SYS_mkdir: case SYS_rmdir: case SYS_unlink: case SYS_chmod: case SYS_chown: case SYS_readlink:
        p = t->a; break;
    case SYS_openat: case SYS_fstatat: case SYS_unlinkat: case SYS_mkdirat: case SYS_faccessat:
        p = t->b; break;
    }
    if (p && copyinstr(t->chemin, p, sizeof t->chemin) < 0) t->chemin[0] = 0;
    for (char *s = t->chemin; *s; s++) if ((unsigned char)*s < ' ') *s = '?';   /* une ligne par appel */
}
