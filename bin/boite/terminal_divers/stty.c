static int fait_stty(int ac, char **av)
{
    static const struct { const char *n; unsigned bit; } d[] = { { "icanon", ICANON }, { "echo", ECHO }, { "echoe", ECHOE }, { "echok", ECHOK }, { "echonl", ECHONL }, { "isig", ISIG } };
    static const struct { const char *n; unsigned bit; } s[] = { { "opost", OPOST }, { "onlcr", ONLCR }, { "ocrnl", OCRNL }, { "onlret", ONLRET } };
    struct termios t;
    if (tcgetattr(0, &t)) { echec("stty"); return 1; }
    if (ac == 1 || !strcmp(av[1], "-a")) {
        for (int k = 0; k < 6; k++) printf("%s%s%s", k ? " " : "", t.c_lflag & d[k].bit ? "" : "-", d[k].n);
        printf("\n");
        for (int k = 0; k < 4; k++) printf("%s%s%s", k ? " " : "", t.c_oflag & s[k].bit ? "" : "-", s[k].n);
        printf("\nintr = %d; erase = %d; kill = %d; eof = %d; min = %d; time = %d;\n", t.c_cc[VINTR], t.c_cc[VERASE], t.c_cc[VKILL], t.c_cc[VEOF], t.c_cc[VMIN], t.c_cc[VTIME]);
        return 0;
    }
    for (int i = 1; i < ac; i++) {
        const char *a = av[i]; int non = *a == '-', k = 0;
        if (!strcmp(a, "erase") || !strcmp(a, "kill")) {   /* un caractere, ^x, ^- ou undef */
            const char *v = av[++i];
            if (!v) { dprintf(2, "stty: valeur absente pour %s\n", a); return 1; }
            unsigned char c = v[0];
            if (!strcmp(v, "undef") || !strcmp(v, "^-")) c = 0;
            else if (v[0] == '^' && v[1] && !v[2]) c = v[1] == '?' ? 127 : v[1] & 31;
            else if (!v[0] || v[1]) { dprintf(2, "stty: valeur incorrecte : %s\n", v); return 1; }
            t.c_cc[*a == 'e' ? VERASE : VKILL] = c;
            continue;
        }
        if (!strcmp(a, "sane")) { t.c_cc[VERASE] = 127; t.c_cc[VKILL] = 21; t.c_lflag |= ICANON | ECHO | ECHOE | ECHOK | ISIG; t.c_lflag &= ~ECHONL; t.c_oflag = OPOST | ONLCR; continue; }
        int o = 0;
        while (o < 4 && strcmp(a + non, s[o].n)) o++;
        if (o < 4) { if (non) t.c_oflag &= ~s[o].bit; else t.c_oflag |= s[o].bit; continue; }
        while (k < 6 && strcmp(a + non, d[k].n)) k++;
        if (k == 6) { dprintf(2, "stty: reglage non pris en charge : %s\n", a); return 1; }
        if (non) t.c_lflag &= ~d[k].bit; else t.c_lflag |= d[k].bit;
    }
    if (tcsetattr(0, TCSANOW, &t)) { echec("stty"); return 1; }
    return 0;
}
