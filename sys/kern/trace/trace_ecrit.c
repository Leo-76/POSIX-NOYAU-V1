static char *nombre(char *p, u64 v, unsigned base)
{
    char b[24]; int n = 0;
    do b[n++] = "0123456789abcdef"[v % base]; while (v /= base);
    while (n) *p++ = b[--n];
    *p++ = ' ';
    return p;
}
void trace_ecrit(const struct trace_appel *t, long r)
{
    if (!cur->trace) return;
    char l[240], *p = l;
    p = nombre(p, cur->pid, 10);
    p = nombre(p, t->num, 10);
    p = nombre(p, t->a, 16); p = nombre(p, t->b, 16); p = nombre(p, t->c, 16);
    p = nombre(p, (u64)r, 16);
    for (const char *s = t->chemin; *s; s++) *p++ = *s;
    *p++ = '\n';
    inode_ecrit(cur->trace, l, cur->trace->size, p - l);
}
