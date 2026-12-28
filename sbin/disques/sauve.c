/* dump et restor : sauvegarde d'une arborescence, complete (niveau 0) ou des seuls changements.
   Format : "OSPDUMP1 niveau depuis\n", puis pour chaque objet une ligne "type mode uid gid taille date chemin\n"
   suivie de ses octets, et "fin\n". Les suppressions ne sont pas enregistrees. */
#include "disques.h"

#define DATES "/etc/dumpdates"

static FILE *sortie;
static long depuis, nombre;
static int erreurs;

static void sauve(const char *chemin, const char *rel)
{
    struct stat st;
    if (lstat(chemin, &st)) { perror(chemin); erreurs++; return; }
    if (strchr(rel, '\n')) { dprintf(2, "dump: nom avec un saut de ligne ignore\n"); erreurs++; return; }
    int dossier = S_ISDIR(st.st_mode), lien = S_ISLNK(st.st_mode);
    if (!dossier && !lien && !S_ISREG(st.st_mode)) return;
    /* les dossiers sont toujours notes : un fichier change doit trouver sa place */
    if (*rel && (dossier || st.st_mtime >= depuis || st.st_ctime >= depuis)) {
        char cible[PATH_MAX];
        ssize_t l = lien ? readlink(chemin, cible, sizeof cible) : 0;
        if (l < 0) { perror(chemin); erreurs++; return; }
        long taille = dossier ? 0 : lien ? l : (long)st.st_size;
        fprintf(sortie, "%c %o %u %u %ld %ld %s\n", dossier ? 'd' : lien ? 'l' : 'f', st.st_mode & 07777,
                st.st_uid, st.st_gid, taille, (long)st.st_mtime, rel);
        if (lien) fwrite(cible, 1, l, sortie);
        else if (!dossier) {
            FILE *f = fopen(chemin, "r");
            long reste = taille;
            char t[4096];
            while (reste) {
                size_t k = reste > (long)sizeof t ? sizeof t : (size_t)reste;
                size_t n = f ? fread(t, 1, k, f) : 0;
                if (n < k) memset(t + n, 0, k - n), erreurs++;
                fwrite(t, 1, k, sortie);
                reste -= k;
            }
            if (f) fclose(f);
        }
        if (!dossier) nombre++;
    }
    if (!dossier) return;
    DIR *d = opendir(chemin);
    if (!d) { perror(chemin); erreurs++; return; }
    for (struct dirent *e; (e = readdir(d)); ) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        char c[PATH_MAX], r[PATH_MAX];
        snprintf(c, sizeof c, "%s/%s", chemin, e->d_name);
        snprintf(r, sizeof r, "%s%s%s", rel, *rel ? "/" : "", e->d_name);
        sauve(c, r);
    }
    closedir(d);
}
/* la date de la derniere sauvegarde d'un niveau inferieur */
static long derniere(const char *dossier, int niveau)
{
    FILE *f = fopen(DATES, "r");
    char l[PATH_MAX + 64], nom[PATH_MAX];
    long date, d = 0;
    int n;
    while (f && fgets(l, sizeof l, f))
        if (sscanf(l, "%d %ld %s", &n, &date, nom) == 3 && n < niveau && !strcmp(nom, dossier) && date > d) d = date;
    if (f) fclose(f);
    return d;
}
COMMANDE(dump)
{
    int note = 0, niveau = 0, i = 1;
    for (; i < ac && av[i][0] == '-'; i++) {
        if (!strcmp(av[i], "-u")) note = 1;
        else if (isdigit((unsigned char)av[i][1]) && !av[i][2]) niveau = av[i][1] - '0';
        else goto usage;
    }
    if (ac - i != 2) goto usage;
    const char *fichier = av[i], *dossier = av[i + 1];
    depuis = niveau ? derniere(dossier, niveau) : 0;
    long maintenant = time(NULL);
    if (!(sortie = fopen(fichier, "w"))) { perror(fichier); return 2; }
    fprintf(sortie, "OSPDUMP1 %d %ld\n", niveau, depuis);
    sauve(dossier, "");
    fputs("fin\n", sortie);
    if (ferror(sortie) || fclose(sortie)) { perror(fichier); return 2; }
    if (note && !erreurs) {
        FILE *f = fopen(DATES, "a");
        if (!f || fprintf(f, "%d %ld %s\n", niveau, maintenant, dossier) < 0 || fclose(f)) { perror(DATES); return 2; }
    }
    printf("niveau %d : %ld fichier(s)\n", niveau, nombre);
    return !!erreurs;
usage:
    dprintf(2, "usage: dump [-0..-9] [-u] archive dossier\n");
    return 2;
}
/* refuse les chemins qui sortiraient du dossier de restitution */
static int sur(const char *c)
{
    if (*c == '/') return 0;
    for (const char *p = c; p; p = strchr(p, '/'), p = p ? p + 1 : NULL)
        if (!strncmp(p, "..", 2) && (!p[2] || p[2] == '/')) return 0;
    return 1;
}
static int voulu(const char *c, int ac, char **av)
{
    if (!ac) return 1;
    for (int i = 0; i < ac; i++) {
        size_t l = strlen(av[i]);
        if (!strncmp(c, av[i], l) && (!c[l] || c[l] == '/')) return 1;
    }
    return 0;
}
COMMANDE(restor)
{
    if (ac < 3 || (strcmp(av[1], "t") && strcmp(av[1], "x"))) {
        dprintf(2, "usage: restor t archive | restor x archive [chemin ...]   (dans le dossier courant)\n");
        return 2;
    }
    int liste = av[1][0] == 't', niveau;
    long d;
    FILE *f = fopen(av[2], "r");
    char l[PATH_MAX + 128];
    if (!f) { perror(av[2]); return 2; }
    if (!fgets(l, sizeof l, f) || sscanf(l, "OSPDUMP1 %d %ld", &niveau, &d) != 2) { dprintf(2, "restor: %s : pas une sauvegarde\n", av[2]); return 2; }
    for (;;) {
        char type;
        unsigned mode, uid, gid;
        long taille, date;
        int debut = 0;
        if (!fgets(l, sizeof l, f)) break;
        if (!strcmp(l, "fin\n")) return !!erreurs;
        if (sscanf(l, "%c %o %u %u %ld %ld %n", &type, &mode, &uid, &gid, &taille, &date, &debut) < 6 || !debut || taille < 0) break;
        char *nom = l + debut;
        nom[strcspn(nom, "\n")] = 0;
        if (!sur(nom)) { dprintf(2, "restor: chemin refuse : %s\n", nom); break; }
        int prend = !liste && voulu(nom, ac - 3, av + 3);
        if (liste) printf("%s%s\n", nom, type == 'd' ? "/" : "");
        if (prend)                                        /* les dossiers parents d'abord */
            for (char *p = strchr(nom, '/'); p; p = strchr(p + 1, '/')) { *p = 0; mkdir(nom, 0755); *p = '/'; }
        char t[4096];
        if (type == 'd') {
            if (prend && mkdir(nom, mode) && errno != EEXIST) perror(nom), erreurs++;
        } else if (type == 'l') {
            if (taille >= (long)sizeof t || fread(t, 1, taille, f) != (size_t)taille) break;
            t[taille] = 0;
            if (prend) { unlink(nom); if (symlink(t, nom)) perror(nom), erreurs++; }
            continue;
        } else {
            FILE *s = NULL;
            if (prend) { unlink(nom); if (!(s = fopen(nom, "w"))) perror(nom), erreurs++; }
            long reste = taille;
            while (reste) {
                size_t k = reste > (long)sizeof t ? sizeof t : (size_t)reste;
                if (fread(t, 1, k, f) != k) { dprintf(2, "restor: sauvegarde tronquee\n"); return 2; }
                if (s && fwrite(t, 1, k, s) != k) perror(nom), erreurs++;
                reste -= k;
            }
            if (s && fclose(s)) perror(nom), erreurs++;
        }
        if (prend) { chmod(nom, mode); if (chown(nom, uid, gid) && !geteuid()) perror(nom), erreurs++; }
    }
    dprintf(2, "restor: sauvegarde abimee ou tronquee\n");
    return 2;
}
