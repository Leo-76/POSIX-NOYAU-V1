/* mtree -c [-p dossier] > description : decrit un arbre (type, droits, proprietaire, taille, SHA-256).
   mtree [-f description] [-p dossier] : compare l'arbre a la description. Code 0 sans ecart, 2 avec.
   Une ligne par objet : ./chemin type mode uid gid taille somme. Les noms avec blancs sont sautes,
   et signales. */
#include <libc.h>
#include <sha256.h>

#define MAX 2048
static char *chemin[MAX], *fiche[MAX];
static char vu[MAX];
static int n, faute;

static void decrit(const char *p, const struct stat *s, char *t, size_t taille)
{
    char somme[SHA256_DIGEST_STRING_LENGTH] = "-";
    const char *type = S_ISDIR(s->st_mode) ? "dossier" : S_ISREG(s->st_mode) ? "fichier" : S_ISLNK(s->st_mode) ? "lien" : "special";
    if (S_ISREG(s->st_mode) && !SHA256_File(p, somme)) { perror(p); strcpy(somme, "illisible"); faute = 1; }
    snprintf(t, taille, "%s %04o %u %u %ld %s", type, (unsigned)(s->st_mode & 07777), (unsigned)s->st_uid,
             (unsigned)s->st_gid, S_ISREG(s->st_mode) ? (long)s->st_size : 0L, somme);
}

static void parcourt(const char *rel, int creation)
{
    struct stat s;
    char t[256];
    if (lstat(rel, &s)) { perror(rel); faute = 1; return; }
    decrit(rel, &s, t, sizeof t);
    if (creation) printf("%s %s\n", rel, t);
    else {
        int i = 0;
        while (i < n && strcmp(chemin[i], rel)) i++;
        if (i == n) { printf("en trop : %s\n", rel); faute = 1; }
        else {
            vu[i] = 1;
            if (strcmp(fiche[i], t)) { printf("different : %s\n  attendu %s\n  trouve  %s\n", rel, fiche[i], t); faute = 1; }
        }
    }
    if (!S_ISDIR(s.st_mode)) return;
    DIR *d = opendir(rel);
    if (!d) { perror(rel); faute = 1; return; }
    struct dirent *e;
    while ((e = readdir(d))) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        char p[PATH_MAX];
        if (strpbrk(e->d_name, " \t\n") || snprintf(p, sizeof p, "%s/%s", rel, e->d_name) >= (int)sizeof p) {
            dprintf(2, "mtree: nom saute dans %s\n", rel);
            faute = 1;
            continue;
        }
        parcourt(p, creation);
    }
    closedir(d);
}

int main(int ac, char **av)
{
    int c, creation = 0;
    const char *description = NULL, *dossier = ".";
    while ((c = getopt(ac, av, "cf:p:")) != -1) {
        if (c == 'c') creation = 1;
        else if (c == 'f') description = optarg;
        else if (c == 'p') dossier = optarg;
        else goto usage;
    }
    if (optind != ac) goto usage;
    if (!creation) {
        /* la description est lue avant de changer de dossier */
        FILE *f = description ? fopen(description, "r") : stdin;
        if (!f) { perror(description); return 1; }
        char *l = NULL;
        size_t cap = 0;
        while (getline(&l, &cap, f) > 0) {
            l[strcspn(l, "\n")] = 0;
            char *e = strchr(l, ' ');
            if (*l != '.' || !e) continue;
            *e++ = 0;
            if (n == MAX) { dprintf(2, "mtree: description trop longue\n"); return 1; }
            chemin[n] = strdup(l);
            fiche[n++] = strdup(e);
        }
        if (!n) { dprintf(2, "mtree: description vide\n"); return 1; }
    }
    if (chdir(dossier)) { perror(dossier); return 1; }
    parcourt(".", creation);
    for (int i = 0; !creation && i < n; i++) if (!vu[i]) { printf("manque : %s\n", chemin[i]); faute = 1; }
    return fflush(stdout) ? 1 : faute ? 2 : 0;
usage:
    dprintf(2, "usage: mtree [-c] [-f description] [-p dossier]\n");
    return 1;
}
