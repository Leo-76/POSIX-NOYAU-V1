static unsigned crc_octet(unsigned c, unsigned char o)
{
    c ^= (unsigned)o << 24;
    for (int k = 0; k < 8; k++) c = c & 0x80000000u ? (c << 1) ^ 0x04c11db7u : c << 1;
    return c;
}
static int fait_cksum(int ac, char **av)
{
    int i = 1;
    do {
        const char *nom = i < ac ? av[i] : NULL;
        int f = nom ? open(nom, O_RDONLY) : 0;
        if (f < 0) { echec(nom); continue; }
        unsigned c = 0; unsigned long n = 0; unsigned char b[1024]; ssize_t r;
        while ((r = read(f, b, sizeof b)) > 0) { for (ssize_t k = 0; k < r; k++) c = crc_octet(c, b[k]); n += r; }
        if (r < 0) echec(nom ? nom : "lecture");
        for (unsigned long l = n; l; l >>= 8) c = crc_octet(c, l & 0xff);
        printf("%u %lu", ~c, n);
        if (nom) printf(" %s", nom);
        printf("\n");
        if (nom) close(f);
    } while (++i < ac);
    return erreur;
}
