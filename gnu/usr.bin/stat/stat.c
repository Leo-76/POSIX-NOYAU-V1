/* stat [-L] [-c format] fichier... : ce que le systeme sait d'un fichier */
#include "libc.h"

static const char *genre(const struct stat *s)
{
    if (S_ISREG(s->st_mode)) return s->st_size ? "fichier ordinaire" : "fichier vide";
    if (S_ISDIR(s->st_mode)) return "repertoire";
    if (S_ISLNK(s->st_mode)) return "lien symbolique";
    if (S_ISCHR(s->st_mode)) return "peripherique caractere";
    if (S_ISBLK(s->st_mode)) return "peripherique bloc";
    if (S_ISFIFO(s->st_mode)) return "tube nomme";
    return "prise";
}
static void droits(mode_t m, char *t)
{
    t[0] = S_ISDIR(m) ? 'd' : S_ISLNK(m) ? 'l' : S_ISCHR(m) ? 'c' : S_ISBLK(m) ? 'b' : S_ISFIFO(m) ? 'p' : S_ISREG(m) ? '-' : 's';
    for (int i = 0; i < 9; i++) t[1 + i] = m & (0400 >> i) ? "rwx"[i % 3] : '-';
    if (m & S_ISUID) t[3] = t[3] == 'x' ? 's' : 'S';
    if (m & S_ISGID) t[6] = t[6] == 'x' ? 's' : 'S';
    if (m & S_ISVTX) t[9] = t[9] == 'x' ? 't' : 'T';
    t[10] = 0;
}
static void date(time_t v)
{
    char t[32];
    strftime(t, sizeof t, "%Y-%m-%d %H:%M:%S", localtime(&v));
    fputs(t, stdout);
}
static void affiche(const char *f, const char *nom, const struct stat *s)
{
    for (; *f; f++) {
        if (*f != '%' || !f[1]) { putchar(*f); continue; }
        struct passwd *u; struct group *g; char t[12];
        switch (*++f) {
        case 'n': fputs(nom, stdout); break;
        case 's': printf("%ld", (long)s->st_size); break;
        case 'a': printf("%o", (unsigned)(s->st_mode & 07777)); break;
        case 'A': droits(s->st_mode, t); fputs(t, stdout); break;
        case 'u': printf("%u", (unsigned)s->st_uid); break;
        case 'g': printf("%u", (unsigned)s->st_gid); break;
        case 'U': u = getpwuid(s->st_uid); fputs(u ? u->pw_name : "?", stdout); break;
        case 'G': g = getgrgid(s->st_gid); fputs(g ? g->gr_name : "?", stdout); break;
        case 'h': printf("%lu", (unsigned long)s->st_nlink); break;
        case 'i': printf("%lu", (unsigned long)s->st_ino); break;
        case 'F': fputs(genre(s), stdout); break;
        case 'X': printf("%ld", (long)s->st_atime); break;
        case 'Y': printf("%ld", (long)s->st_mtime); break;
        case 'Z': printf("%ld", (long)s->st_ctime); break;
        case 'x': date(s->st_atime); break;
        case 'y': date(s->st_mtime); break;
        case 'z': date(s->st_ctime); break;
        case '%': putchar('%'); break;
        default: putchar('%'); putchar(*f);
        }
    }
}

int main(int ac, char **av)
{
    const char *format = NULL;
    int i = 1, suivre = 0, erreur = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (!strcmp(av[i], "-L")) suivre = 1;
        else if (!strcmp(av[i], "-c") && i + 1 < ac) format = av[++i];
        else goto usage;
    }
    if (i == ac) goto usage;
    for (; i < ac; i++) {
        struct stat s;
        if ((suivre ? stat : lstat)(av[i], &s)) { perror(av[i]); erreur = 1; continue; }
        if (format) { affiche(format, av[i], &s); putchar('\n'); }
        else affiche("  fichier : %n\n  genre   : %F\n  taille  : %s\n  inode   : %i   liens : %h\n"
                     "  droits  : %a (%A)   %U (%u) / %G (%g)\n  acces   : %x\n  modifie : %y\n  change  : %z\n", av[i], &s);
    }
    return fflush(stdout) ? 1 : erreur;
usage:
    dprintf(2, "usage: stat [-L] [-c format] fichier...\n");
    return 1;
}
