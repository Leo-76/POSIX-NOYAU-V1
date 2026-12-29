static int usage(const char *texte) { dprintf(2, "usage: %s\n", texte); return 2; }
/* valeur d'une option : collee a la lettre, sinon argument suivant */
static char *valeur(char *o, int *i, int ac, char **av) { return o[1] ? o + 1 : *i + 1 < ac ? av[++*i] : NULL; }

/* ---------- file [-dh] [-M fichier] [-m fichier] | -i [-h] fichier... ---------- */
/* un test d'un fichier de motifs : position, type, masque, comparaison, valeur, message */
struct motif { int suite, taille; char genre, op; unsigned long long pos, masque, v; char *texte, *message; size_t n; };
static struct motif *motifs; static int nmotifs;
static int motif_ligne(char *l)
{
    struct motif m = { 0 };
    char *champ[3];
    for (int k = 0; k < 3; k++) {
        while (*l == ' ' || *l == '\t') l++;
        champ[k] = l;
        if (!*l) return -1;
        while (*l && *l != ' ' && *l != '\t') { if (*l == '\\' && l[1]) l++; l++; }
        if (*l) *l++ = 0;
    }
    while (*l == ' ' || *l == '\t') l++;
    m.message = strdup(l);
    char *p = champ[0], *f;
    if (*p == '>') m.suite = 1, p++;
    m.pos = strtoull(p, &f, 0);
    if (f == p || *f) return -1;
    p = champ[1];
    char *et = strchr(p, '&');
    m.masque = ~0ULL;
    if (et) { *et++ = 0; m.masque = strtoull(et, &f, 0); if (*f) return -1; }
    if (!strcmp(p, "s") || !strcmp(p, "string")) m.genre = 's';
    else if (!strcmp(p, "byte")) m.genre = 'd', m.taille = 1;
    else if (!strcmp(p, "short")) m.genre = 'd', m.taille = 2;
    else if (!strcmp(p, "long")) m.genre = 'd', m.taille = 8;
    else if (*p == 'd' || *p == 'u') {
        m.genre = *p++; m.taille = 4;
        if (*p == 'C') m.taille = 1, p++; else if (*p == 'S') m.taille = 2, p++; else if (*p == 'I') p++; else if (*p == 'L') m.taille = 8, p++;
        else if (*p) { m.taille = strtol(p, &p, 10); if (m.taille != 1 && m.taille != 2 && m.taille != 4 && m.taille != 8) return -1; }
        if (*p) return -1;
    } else return -1;
    p = champ[2];
    m.op = '=';
    if (m.genre == 's') {
        char *d = m.texte = malloc(strlen(p) + 1);
        while (*p) {
            if (*p != '\\') { *d++ = *p++; continue; }
            p++;
            if (*p >= '0' && *p <= '7') { int c = 0; for (int k = 0; k < 3 && *p >= '0' && *p <= '7'; k++) c = c * 8 + *p++ - '0'; *d++ = c; continue; }
            const char *q = *p ? strchr("abfnrtv", *p) : NULL;
            *d++ = q ? "\a\b\f\n\r\t\v"[q - "abfnrtv"] : *p;
            if (*p) p++;
        }
        m.n = d - m.texte;
    } else {
        if (strchr("=<>&^x", *p) && *p) m.op = *p++;
        if (m.op != 'x') { m.v = strtoull(p, &f, 0); if (f == p || *f) return -1; }
    }
    motifs = realloc(motifs, (nmotifs + 1) * sizeof *motifs);
    motifs[nmotifs++] = m;
    return 0;
}
static int motifs_lit(const char *chemin)
{
    FILE *f = fopen(chemin, "r");
    if (!f) { echec(chemin); return -1; }
    char *l = NULL; size_t cap = 0; int n = 0;
    while (ligne_de(f, &l, &cap)) {
        n++;
        if (!*l || *l == '#') continue;
        if (motif_ligne(l)) { dprintf(2, "file: %s, ligne %d : test incorrect\n", chemin, n); fclose(f); return -1; }
    }
    fclose(f);
    return 0;
}
/* applique un test ; *x recoit la valeur lue */
static int motif_bon(const struct motif *m, int fd, unsigned long long *x, char *s, size_t ns)
{
    if (lseek(fd, m->pos, SEEK_SET) < 0) return 0;
    if (m->genre == 's') {
        size_t n = m->n < ns ? m->n : ns - 1;
        if (read(fd, s, n) != (ssize_t)n) return 0;
        s[n] = 0;
        return n == m->n && !memcmp(s, m->texte, n);
    }
    unsigned char b[8];
    if (read(fd, b, m->taille) != m->taille) return 0;
    unsigned long long v = 0, v2 = m->v;
    for (int k = m->taille - 1; k >= 0; k--) v = v << 8 | b[k];     /* machine petit-boutiste */
    v &= m->masque;
    int bits = 64 - 8 * m->taille;
    if (bits) { v = v << bits >> bits; v2 = v2 << bits >> bits; }
    long long a = (long long)(v << bits) >> bits, c = (long long)(v2 << bits) >> bits;
    *x = m->genre == 'd' ? (unsigned long long)a : v;
    switch (m->op) {
    case 'x': return 1;
    case '<': return m->genre == 'd' ? a < c : v < v2;
    case '>': return m->genre == 'd' ? a > c : v > v2;
    case '&': return (v & v2) == v2;
    case '^': return (v & v2) != v2;
    }
    return v == v2;
}
/* le message est un format de printf avec au plus une conversion */
static void motif_message(const struct motif *m, unsigned long long v, const char *s)
{
    for (const char *p = m->message; *p; p++) {
        if (*p == '\\' && p[1]) { p++; putchar(*p == 'n' ? '\n' : *p == 't' ? '\t' : *p); continue; }
        if (*p != '%') { putchar(*p); continue; }
        if (p[1] == '%') { putchar('%'); p++; continue; }
        char f[24] = "%"; size_t n = 1;
        for (p++; *p && strchr("-+ #0123456789.", *p) && n < 16; p++) f[n++] = *p;
        if (!*p) break;
        if (*p == 's') { f[n] = 's'; if (m->genre == 's') printf(f, s); else { char t[24]; snprintf(t, sizeof t, "%llu", v); printf(f, t); } }
        else if (*p == 'c') { f[n] = 'c'; printf(f, (int)v); }
        else if (strchr("diouxX", *p)) { f[n++] = 'l'; f[n++] = 'l'; f[n] = *p; printf(f, v); }
    }
}
static int motifs_applique(int fd)
{
    char s[256];
    for (int i = 0; i < nmotifs; i++) {
        unsigned long long v = 0;
        if (motifs[i].suite || !motif_bon(&motifs[i], fd, &v, s, sizeof s)) continue;
        motif_message(&motifs[i], v, s);
        for (int k = i + 1; k < nmotifs && motifs[k].suite; k++)
            if (motif_bon(&motifs[k], fd, &v, s, sizeof s)) { putchar(' '); motif_message(&motifs[k], v, s); }
        return 1;
    }
    return 0;
}
/* tests du systeme : d'abord a une position fixe, puis d'apres le contenu */
static const char *nature(const unsigned char *b, ssize_t n)
{
    if (n >= 18 && !memcmp(b, "\177ELF", 4)) return b[16] == 1 ? "ELF relocatable object" : b[4] == 1 ? "ELF 32-bit executable" : "ELF 64-bit executable";
    if (n >= 8 && !memcmp(b, "!<arch>\n", 8)) return "current ar archive";
    if (n >= 262 && !memcmp(b + 257, "ustar", 5)) return "tar archive";
    if (n >= 6 && !memcmp(b, "070707", 6)) return "cpio archive";
    if (n >= 2 && b[0] == 0x1f && b[1] == 0x8b) return "gzip compressed data";
    if (n >= 2 && b[0] == 0x1f && b[1] == 0x9d) return "compressed data (.Z)";
    int huit = 0;
    for (ssize_t i = 0; i < n; i++) {
        if (!b[i] || (b[i] < 32 && !strchr("\t\n\v\f\r\b\033", b[i]))) return "data";
        huit |= b[i] >= 128;
    }
    const char *t = (const char *)b;
    if (n > 2 && b[0] == '#' && b[1] == '!') return "commands text";
    if (!strncmp(t, "#include", 8) || strstr(t, "\n#include") || strstr(t, "\nint main(") || !strncmp(t, "int main(", 9)) return "c program text";
    /* FORTRAN : une instruction d'unite de programme en colonne 7 */
    for (const char *l = t; l; l = strchr(l, '\n'), l = l ? l + 1 : NULL)
        if (!strncmp(l, "      ", 6) && (!strncasecmp(l + 6, "program ", 8) || !strncasecmp(l + 6, "subroutine ", 11) || !strncasecmp(l + 6, "implicit ", 9))) return "fortran program text";
    return huit ? "text, non-ASCII" : "ASCII text";
}
static int fait_file(int ac, char **av)
{
    static const char *u = "file [-dh] [-M fichier] [-m fichier] fichier... ; file -i [-h] fichier...";
    int i = 1, simple = 0, lien = 0, defaut = 0, seuls = 0, ajoutes = 0;
    int rang_d = -1;                    /* place des tests du systeme parmi ceux de -m et -M */
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'i') simple = 1;
            else if (*o == 'h') lien = 1;
            else if (*o == 'd') { defaut = 1; rang_d = nmotifs; }
            else if (*o == 'm' || *o == 'M') {
                char l = *o, *v = valeur(o, &i, ac, av);
                if (!v) return usage(u);
                if (l == 'M') seuls = 1; else ajoutes = 1;
                if (motifs_lit(v)) return 1;
                break;
            } else return usage(u);
        }
    }
    if (i >= ac || (simple && (defaut || seuls || ajoutes))) return usage(u);
    /* -M sans -d : pas de tests du systeme ; sans -d, ils viennent apres ceux de -m */
    int systeme = defaut || !seuls;
    if (rang_d < 0) rang_d = nmotifs;
    for (; i < ac; i++) {
        struct stat s; const char *t = NULL;
        static unsigned char b[4097];
        if ((lien || stat(av[i], &s)) && lstat(av[i], &s)) { printf("%s: cannot open (%s)\n", av[i], strerror(errno)); continue; }
        if (S_ISLNK(s.st_mode)) {
            char but[PATH_MAX]; ssize_t k = readlink(av[i], but, sizeof but - 1);
            but[k < 0 ? 0 : k] = 0;
            printf("%s: symbolic link to %s\n", av[i], but); continue;
        }
        if (S_ISDIR(s.st_mode)) t = "directory";
        else if (S_ISFIFO(s.st_mode)) t = "fifo";
        else if (S_ISCHR(s.st_mode)) t = "character special";
        else if (S_ISBLK(s.st_mode)) t = "block special";
        else if (S_ISSOCK(s.st_mode)) t = "socket";
        else if (simple) t = "regular file";
        else if (!s.st_size) t = "empty";
        else {
            int f = open(av[i], O_RDONLY);
            if (f < 0) { printf("%s: cannot open (%s)\n", av[i], strerror(errno)); continue; }
            ssize_t n = read(f, b, sizeof b - 1);
            if (n < 0) n = 0;
            b[n] = 0;
            printf("%s: ", av[i]);
            /* les tests de l'utilisateur places avant -d passent d'abord */
            int tous = nmotifs, pris = 0;
            nmotifs = rang_d; pris = motifs_applique(f); nmotifs = tous;
            if (!pris && systeme) {
                t = nature(b, n);
                if (rang_d < tous && (!strcmp(t, "data") || !strcmp(t, "ASCII text") || !strcmp(t, "text, non-ASCII"))) {
                    struct motif *d = motifs; motifs += rang_d; nmotifs = tous - rang_d;
                    pris = motifs_applique(f); motifs = d; nmotifs = tous;
                    if (pris) t = NULL;
                }
                if (t) fputs(t, stdout);
            } else if (!pris) {
                struct motif *d = motifs; motifs += rang_d; nmotifs = tous - rang_d;
                pris = motifs_applique(f); motifs = d; nmotifs = tous;
                if (!pris) fputs("data", stdout);
            }
            putchar('\n');
            close(f);
            continue;
        }
        printf("%s: %s\n", av[i], t);
    }
    return 0;
}
