static int fait_tabs(int ac, char **av)
{
    static const struct { const char *nom, *liste; } formats[] = {
        { "-a", "1,10,16,36,72" }, { "-a2", "1,10,16,40,72" }, { "-c", "1,8,12,16,20,55" }, { "-c2", "1,6,10,14,49" },
        { "-c3", "1,6,10,14,18,22,26,30,34,38,42,46,50,54,58,62,67" }, { "-f", "1,7,11,15,19,23" },
        { "-p", "1,5,9,13,17,21,25,29,33,37,41,45,49,53,57,61" }, { "-s", "1,10,55" }, { "-u", "1,12,20,44" },
    };
    const char *type = NULL, *liste = NULL;
    int pas = 8, err, i, pos[64], n = 0;
    for (i = 1; i < ac; i++) {
        const char *a = av[i];
        if (!strcmp(a, "--")) { i++; break; }
        if (!strncmp(a, "-T", 2)) { type = a[2] ? a + 2 : av[++i]; if (!type) goto usage; }
        else if (a[0] == '-' && isdigit(a[1]) && !a[2]) pas = a[1] - '0';
        else if (a[0] == '-') {
            unsigned k = 0;
            while (k < sizeof formats / sizeof *formats && strcmp(a, formats[k].nom)) k++;
            if (k == sizeof formats / sizeof *formats) goto usage;
            liste = formats[k].liste;
        } else break;
    }
    if (setupterm((char *)type, 1, &err) != OK) { dprintf(2, "tabs: terminal inconnu\n"); return 1; }
    int cols = tigetnum("cols") > 0 ? tigetnum("cols") : 80;
    if (!tp_chaine("tbc") || !tp_chaine("hts")) { dprintf(2, "tabs: ce terminal n'a pas de taquets reglables\n"); return 1; }
    /* liste explicite : des arguments separes par des virgules ou des blancs, "+n" relatif au precedent */
    char tout[256] = "";
    if (liste) snprintf(tout, sizeof tout, "%s", liste);
    for (; i < ac; i++) { size_t l = strlen(tout); snprintf(tout + l, sizeof tout - l, ",%s", av[i]); }
    for (char *p = tout; *p; ) {
        while (*p == ',' || *p == ' ') p++;
        if (!*p) break;
        int relatif = *p == '+', v;
        if (relatif) p++;
        if (!isdigit(*p) || (relatif && !n)) goto usage;
        v = strtol(p, &p, 10);
        if (relatif) v += pos[n - 1];
        if (v < 1 || (n && v <= pos[n - 1]) || n >= 64) goto usage;
        pos[n++] = v;
    }
    if (!n && pas > 0) for (int c = 1 + pas; c <= cols && n < 64; c += pas) pos[n++] = c;
    tp_envoie("cr"); tp_envoie("tbc");
    int col = 1;
    for (int k = 0; k < n && pos[k] <= cols; k++) {
        while (col < pos[k]) putchar(' '), col++;
        fflush(stdout); tp_envoie("hts");
    }
    tp_envoie("cr");
    printf("\n"); fflush(stdout);
    return 0;
usage:
    dprintf(2, "usage: tabs [-n|-a|-a2|-c|-c2|-c3|-f|-p|-s|-u] [-T type]\n       tabs [-T type] n[[,[+]n]...]\n");
    return 1;
}
