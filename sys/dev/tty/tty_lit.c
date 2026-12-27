static long maitre_lit(struct tty *t, u64 buf, u64 n, int nonblock)
{
    if (!n) return 0;
    while (t->slu == t->secr) {
        if (t->deja_ouvert && !t->ouverts) return 0;
        if (nonblock) return -EAGAIN;
        if (dormir(t->sortie)) return -ERESTART;
    }
    u64 i = 0;
    while (i < n && t->slu != t->secr) ((char *)buf)[i++] = (char)t->sortie[t->slu++ % SORTIE];
    reveiller(t->sortie);               /* de la place pour l'esclave */
    return (long)i;
}
static long maitre_ecrit(struct tty *t, u64 buf, u64 n, int nonblock)
{
    for (u64 i = 0; i < n; i++) {
        while (t->ecrit - t->lu >= TAILLE - 260) {
            if (nonblock) return i ? (long)i : -EAGAIN;
            if (dormir(&t->lu)) return i ? (long)i : -ERESTART;
        }
        recoit(t, ((const u8 *)buf)[i]);
    }
    return (long)n;
}

long tty_lit(u32 rdev, u64 buf, u64 n, int nonblock)
{
    int m;
    struct tty *t = tty_de(rdev, &m);
    if (!t) return -ENXIO;
    if (m) return maitre_lit(t, buf, n, nonblock);
    if (t != CONSOLE && !t->maitre) return 0;
    int r = arriere_plan(t, SIGTTIN);
    if (r) return r;
    if (!n) return 0;
    int canon = t->tio.c_lflag & ICANON;
    u64 min = canon ? 1 : t->tio.c_cc[VMIN], delai = canon ? 0 : t->tio.c_cc[VTIME] * (HZ / 10);
    if (min > n) min = n;
    u64 debut = tics, i = 0;
    for (;;) {
        int avait = t->lu != t->ecrit;
        i = copie(t, buf, i, n);
        if (canon ? avait : (min ? i >= min : i > 0)) break;
        if (!canon && !min && !delai) break;                       /* MIN=0, TIME=0 */
        if (!canon && delai) {
            if (!min && tics - debut >= delai) break;              /* delai depuis l'appel */
            if (min && i && tics - t->dernier_octet >= delai) break;  /* delai entre deux octets */
        }
        if (nonblock) return i ? (long)i : -EAGAIN;
        int interrompu = dormir(t->pret);
        if (interrompu) return i ? (long)i : interrompu;
        if (t != CONSOLE && !t->maitre) break;                     /* raccroche */
        if ((r = arriere_plan(t, SIGTTIN))) return i ? (long)i : r;
    }
    return (long)i;
}
