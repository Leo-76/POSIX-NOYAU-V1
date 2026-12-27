/* remplace l'empreinte d'un compte (ou l'ajoute) : ecriture a part puis renommage */
#include <libc.h>
#include <auth.h>

#define NEUF "/etc/shadow.neuf"
int shadow_ecrit(const char *nom, const char *empreinte)
{
    int fd = open(NEUF, O_WRONLY | O_CREAT | O_EXCL, 0600);   /* sert aussi de verrou */
    if (fd < 0) return -1;
    FILE *f = fopen("/etc/shadow", "r");
    char l[256]; int vu = 0, faux = !f; size_t n = strlen(nom);
    while (f && fgets(l, sizeof l, f)) {
        if (!strncmp(l, nom, n) && l[n] == ':') { faux |= dprintf(fd, "%s:%s\n", nom, empreinte) < 0; vu = 1; }
        else faux |= dprintf(fd, "%s", l) < 0;
    }
    if (f) fclose(f);
    if (!vu) faux |= dprintf(fd, "%s:%s\n", nom, empreinte) < 0;
    faux |= close(fd) != 0;
    if (faux || rename(NEUF, "/etc/shadow")) { unlink(NEUF); return -1; }
    return 0;
}
