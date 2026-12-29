/* pciconf -l : les appareils PCI trouves au demarrage (/dev/pci), avec le nom de leur classe. */
#include <libc.h>

static const char *classe(unsigned c)
{
    static const char *const noms[] = { "ancien", "stockage", "reseau", "affichage", "multimedia", "memoire", "pont",
        "communication", "systeme", "entree", "station", "processeur", "bus serie", "radio" };
    return c < sizeof noms / sizeof *noms ? noms[c] : "autre";
}

int main(int ac, char **av)
{
    if (ac != 2 || strcmp(av[1], "-l")) { dprintf(2, "usage: pciconf -l\n"); return 2; }
    FILE *f = fopen("/dev/pci", "r");
    if (!f) { perror("/dev/pci"); return 1; }
    char l[128];
    while (fgets(l, sizeof l, f)) {
        char *ident = strchr(l, ' '), *cl = ident ? strchr(ident + 1, ' ') : NULL;
        if (!cl) continue;
        *ident++ = 0;
        *cl++ = 0;
        unsigned code = strtoul(cl, NULL, 16);
        printf("pci %s  %s  classe 0x%06x (%s)\n", l, ident, code, classe(code >> 16));
    }
    fclose(f);
    return fflush(stdout) ? 1 : 0;
}
