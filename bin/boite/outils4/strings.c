/* ---------- strings ---------- */
static int fait_strings(int ac, char **av)
{
    int i = 1; long min = 4; char base = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'a') continue;
            char l = *o, *v = valeur(o, &i, ac, av);
            if (!v) return usage("strings [-a] [-t d|o|x] [-n nombre] [fichier...]");
            if (l == 'n') min = atol(v); else if (l == 't' && strchr("dox", *v)) base = *v;
            else return usage("strings [-a] [-t d|o|x] [-n nombre] [fichier...]");
            break;
        }
    }
    if (min < 1 || min > 4096) return usage("strings [-n 1..4096] [fichier...]");
    char *t = malloc(min);
    do {
        FILE *f = ouvre(i < ac ? av[i] : NULL);
        if (!f) continue;
        long pos = 0, n = 0; int c;
        for (;; pos++) {
            c = fgetc(f);
            if (c == '\t' || (c >= 32 && c < 127)) {
                if (n < min) t[n++] = c; else putchar(c);
                if (n == min) {
                    n++;
                    if (base) printf(base == 'd' ? "%ld " : base == 'o' ? "%lo " : "%lx ", pos - min + 1);
                    fwrite(t, 1, min, stdout);
                }
            } else {
                if (n > min) putchar('\n');
                n = 0;
                if (c == EOF) break;
            }
        }
        ferme(f);
    } while (++i < ac);
    return erreur;
}
