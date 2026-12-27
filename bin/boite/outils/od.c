static int fait_od(int ac, char **av)
{
    int i = 1, c = 0, x = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) { c |= !!strchr(av[i], 'c'); x |= !!strchr(av[i], 'x'); }
    FILE *f = ouvre(i < ac ? av[i] : NULL);
    if (!f) return 1;
    unsigned char b[16]; size_t n; long pos = 0;
    while ((n = fread(b, 1, 16, f)) > 0) {
        printf("%07lo", pos);
        for (size_t k = 0; k < n; k++) {
            if (c && b[k] >= 32 && b[k] < 127) printf("   %c", b[k]);
            else if (c && (b[k] == '\n' || b[k] == '\t' || !b[k])) printf("  \\%c", b[k] == '\n' ? 'n' : b[k] == '\t' ? 't' : '0');
            else if (x) printf(" %02x", b[k]);
            else printf(" %03o", b[k]);
        }
        printf("\n"); pos += n;
    }
    printf("%07lo\n", pos);
    return 0;
}
