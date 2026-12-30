/* parcours [dossier] : compte fichiers, dossiers et octets avec opendir, readdir et lstat */
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

static long fichiers, dossiers, octets;

static int parcourt(const char *chemin)
{
    DIR *d = opendir(chemin);
    struct dirent *e;
    if (!d) { perror(chemin); return 1; }
    int faute = 0;
    while ((e = readdir(d))) {
        char fils[1024];
        struct stat s;
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        if (snprintf(fils, sizeof fils, "%s/%s", chemin, e->d_name) >= (int)sizeof fils) { faute = 1; continue; }
        if (lstat(fils, &s)) { perror(fils); faute = 1; continue; }
        if (S_ISDIR(s.st_mode)) { dossiers++; faute |= parcourt(fils); }
        else { fichiers++; if (S_ISREG(s.st_mode)) octets += (long)s.st_size; }
    }
    closedir(d);
    return faute;
}

int main(int ac, char **av)
{
    int faute = parcourt(ac > 1 ? av[1] : ".");
    printf("%ld fichiers, %ld dossiers, %ld octets\n", fichiers, dossiers, octets);
    return faute;
}
