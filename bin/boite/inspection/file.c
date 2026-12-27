static int usage(const char *texte) { dprintf(2, "usage: %s\n", texte); return 2; }
/* valeur d'une option : collee a la lettre, sinon argument suivant */
static char *valeur(char *o, int *i, int ac, char **av) { return o[1] ? o + 1 : *i + 1 < ac ? av[++*i] : NULL; }

/* ---------- file ---------- */
static const char *nature(const unsigned char *b, ssize_t n)
{
    if (n >= 4 && !memcmp(b, "\177ELF", 4)) return "ELF 64-bit executable";
    if (n >= 262 && !memcmp(b + 257, "ustar", 5)) return "tar archive";
    if (n >= 6 && !memcmp(b, "070707", 6)) return "cpio archive";
    for (ssize_t i = 0; i < n; i++)
        if (!b[i] || (b[i] < 32 && !strchr("\t\n\v\f\r\b\033", b[i]))) return "data";
    for (ssize_t i = 0; i < n; i++) if (b[i] >= 128) return "text, non-ASCII";
    if (n > 2 && b[0] == '#' && b[1] == '!') return "commands text";
    if (!strncmp((const char *)b, "#include", 8) || strstr((const char *)b, "\n#include")) return "c program text";
    return "ASCII text";
}
static int fait_file(int ac, char **av)
{
    int i = 1, simple = 0, lien = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'i') simple = 1;
            else if (*o == 'h') lien = 1;
            else return usage("file [-hi] fichier...");
        }
    }
    if (i >= ac) return usage("file [-hi] fichier...");
    for (; i < ac; i++) {
        struct stat s; const char *t;
        static unsigned char b[1025];
        if ((lien || stat(av[i], &s)) && lstat(av[i], &s)) { printf("%s: cannot open (%s)\n", av[i], strerror(errno)); continue; }
        if (S_ISLNK(s.st_mode)) {
            char but[PATH_MAX]; ssize_t k = readlink(av[i], but, sizeof but - 1);
            but[k < 0 ? 0 : k] = 0;
            printf("%s: symbolic link to %s\n", av[i], but); continue;
        }
        if (S_ISDIR(s.st_mode)) t = "directory";
        else if (S_ISFIFO(s.st_mode)) t = "fifo";
        else if (S_ISCHR(s.st_mode)) t = "character special";
        else if (simple) t = "regular file";
        else if (!s.st_size) t = "empty";
        else {
            int f = open(av[i], O_RDONLY);
            if (f < 0) { printf("%s: cannot open (%s)\n", av[i], strerror(errno)); continue; }
            ssize_t n = read(f, b, sizeof b - 1); close(f);
            if (n < 0) n = 0;
            b[n] = 0; t = nature(b, n);
        }
        printf("%s: %s\n", av[i], t);
    }
    return 0;
}
