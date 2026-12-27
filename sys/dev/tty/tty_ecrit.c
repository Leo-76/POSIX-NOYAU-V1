long tty_ecrit(u32 rdev, u64 buf, u64 n, int nonblock)
{
    int m;
    struct tty *t = tty_de(rdev, &m);
    if (!t) return -ENXIO;
    if (m) return maitre_ecrit(t, buf, n, nonblock);
    if (t != CONSOLE && !t->maitre) return -EIO;
    if (t->tio.c_lflag & TOSTOP) { int r = arriere_plan(t, SIGTTOU); if (r) return r; }
    while (t->suspendu) if (dormir(&t->suspendu)) return -ERESTART;
    for (u64 i = 0; i < n; i++) {
        while (t != CONSOLE && place_sortie(t) < 2) {
            if (nonblock) return i ? (long)i : -EAGAIN;
            if (dormir(t->sortie)) return i ? (long)i : -ERESTART;
            if (!t->maitre) return i ? (long)i : -EIO;
        }
        emet(t, ((const u8 *)buf)[i]);
    }
    return (long)n;
}
