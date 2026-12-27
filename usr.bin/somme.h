/* commun a sha256sum et sha512sum : [-c liste] [fichier...] */
#include <libc.h>
#include <crypto.h>

#define COLLE_(a, b) a##b
#define COLLE(a, b) COLLE_(a, b)
static int somme(const char *f, char *hexa)
{
    int fd = strcmp(f, "-") ? open(f, O_RDONLY) : 0;
    if (fd < 0) return -1;
    struct ALGO s; unsigned char b[4096], r[TAILLE]; ssize_t n;
    COLLE(ALGO, _debut)(&s);
    while ((n = read(fd, b, sizeof b)) > 0) COLLE(ALGO, _ajoute)(&s, b, n);
    if (fd) close(fd);
    if (n < 0) return -1;
    COLLE(ALGO, _fin)(&s, r);
    for (int i = 0; i < TAILLE; i++) snprintf(hexa + 2 * i, 3, "%02x", r[i]);
    return 0;
}
static int verifie(const char *nom, const char *liste)
{
    FILE *f = strcmp(liste, "-") ? fopen(liste, "r") : stdin;
    if (!f) { dprintf(2, "%s: %s : %s\n", nom, liste, strerror(errno)); return 1; }
    char l[1024], h[2 * TAILLE + 1]; int faux = 0, lues = 0;
    while (fgets(l, sizeof l, f)) {
        l[strcspn(l, "\n")] = 0;
        if (strlen(l) < 2 * TAILLE + 3 || l[2 * TAILLE] != ' ') continue;
        char *fichier = l + 2 * TAILLE + 2; lues++;
        int bon = !somme(fichier, h) && !strncmp(h, l, 2 * TAILLE);
        printf("%s: %s\n", fichier, bon ? "OK" : "FAILED");
        faux += !bon;
    }
    if (f != stdin) fclose(f);
    return faux || !lues;
}
int main(int ac, char **av)
{
    if (ac == 3 && !strcmp(av[1], "-c")) return verifie(av[0], av[2]);
    char h[2 * TAILLE + 1]; int r = 0;
    for (int i = 1; i < ac || (i == 1 && ac == 1); i++) {
        const char *f = ac == 1 ? "-" : av[i];
        if (somme(f, h)) { dprintf(2, "%s: %s : %s\n", av[0], f, strerror(errno)); r = 1; }
        else printf("%s  %s\n", h, f);
    }
    return r;
}
