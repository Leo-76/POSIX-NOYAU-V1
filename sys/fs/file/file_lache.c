/* rend une reference ; la derniere ferme vraiment */
void file_lache(struct file *f)
{
    if (--f->refs) return;
    gl_fichier_fin(f);
    if (f->sock) sock_ferme(f->sock);
    if (f->kq) kqueue_ferme(f->kq);
    tty_ferme(f);
    struct pipe *p = f->pipe;
    if (p) {
        if (lisible(f)) p->lecteurs--;
        if (ecrivable(f)) p->ecrivains--;
        reveiller(p);
        if (!p->lecteurs && !p->ecrivains) { if (f->ip) f->ip->pipe = NULL; pipe_libere(p); }
    }
    if (f->ip) iput(f->ip);
}
