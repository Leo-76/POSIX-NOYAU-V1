/* adduser [-u numero] [-g groupe] [-c commentaire] [-d dossier] [-s shell] nom : cree un compte
   (root). Le compte est verrouille (« * » dans /etc/shadow) : « passwd nom » lui donne un mot de passe. */
#include "../comptes.h"
#include <auth.h>

static int usage(void)
{
    dprintf(2, "usage: adduser [-u numero] [-g groupe] [-c commentaire] [-d dossier] [-s shell] nom\n");
    return 1;
}

static int bon_nom(const char *s)
{
    size_t l = strlen(s);
    if (!l || l > 31 || !(islower((unsigned char)*s) || *s == '_')) return 0;
    for (; *s; s++) if (!(islower((unsigned char)*s) || isdigit((unsigned char)*s) || *s == '_' || *s == '-')) return 0;
    return 1;
}

/* ni « : » ni fin de ligne dans un champ */
static int bon_champ(const char *s) { return !strpbrk(s, ":\n"); }

/* ajoute une ligne a une copie du fichier, puis la met a sa place */
static int ajoute(const char *fichier, const char *ligne)
{
    int fd = open("/etc/adduser.neuf", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return -1;
    int faux = recopie(fichier, fd) || write(fd, ligne, strlen(ligne)) != (ssize_t)strlen(ligne) || fchmod(fd, 0644);
    if (close(fd) || faux || rename("/etc/adduser.neuf", fichier)) { unlink("/etc/adduser.neuf"); return -1; }
    return 0;
}

int main(int ac, char **av)
{
    long uid = -1;
    const char *groupe = NULL, *commentaire = "", *dossier = NULL, *shell = "/bin/sh";
    int c;
    while ((c = getopt(ac, av, "u:g:c:d:s:")) != -1) {
        if (c == 'u') {
            char *f;
            uid = strtol(optarg, &f, 10);
            if (*f || f == optarg || uid <= 0 || uid > 60000) return usage();
        } else if (c == 'g') groupe = optarg;
        else if (c == 'c') commentaire = optarg;
        else if (c == 'd') dossier = optarg;
        else if (c == 's') shell = optarg;
        else return usage();
    }
    if (ac - optind != 1) return usage();
    const char *nom = av[optind];
    if (!bon_nom(nom)) { dprintf(2, "adduser: nom refuse (minuscules, chiffres, _ et -, 31 au plus)\n"); return 1; }
    if (!bon_champ(commentaire) || !bon_champ(shell) || *shell != '/' || (dossier && (!bon_champ(dossier) || *dossier != '/')))
        return usage();
    if (geteuid()) { dprintf(2, "adduser: reserve a root\n"); return 1; }
    char maison[PATH_MAX], ligne[PATH_MAX + 256];
    if (!dossier) { snprintf(maison, sizeof maison, "/home/%s", nom); dossier = maison; }

    int verrou = verrouille("adduser"), rendu = 1;
    if (verrou < 0) return 1;
    close(verrou);
    if (getpwnam(nom)) { dprintf(2, "adduser: le compte %s existe deja\n", nom); goto fin; }
    if (uid >= 0 && getpwuid(uid)) { dprintf(2, "adduser: le numero %ld est pris\n", uid); goto fin; }
    long gid = -1;
    int nouveau_groupe = 0;
    if (groupe) {
        struct group *g = getgrnam(groupe);
        if (!g) { dprintf(2, "adduser: groupe inconnu : %s\n", groupe); goto fin; }
        gid = g->gr_gid;
    } else {
        if (getgrnam(nom)) { dprintf(2, "adduser: le groupe %s existe deja (-g %s pour l'employer)\n", nom, nom); goto fin; }
        nouveau_groupe = 1;
    }
    if (uid < 0)
        for (uid = 1001; uid <= 60000 && (getpwuid(uid) || (nouveau_groupe && getgrgid(uid))); uid++) { }
    if (nouveau_groupe) {
        for (gid = uid; gid <= 60000 && getgrgid(gid); gid++) { }
    }
    if (mkdir(dossier, 0755) && errno != EEXIST) { perror(dossier); goto fin; }
    struct stat st;
    if (stat(dossier, &st) || !S_ISDIR(st.st_mode) || (st.st_uid && st.st_uid != (uid_t)uid)) {
        dprintf(2, "adduser: %s appartient a un autre ou n'est pas un dossier\n", dossier);
        goto fin;
    }
    if (shadow_ecrit(nom, "*")) { dprintf(2, "adduser: ecriture de /etc/shadow impossible\n"); goto fin; }
    if (nouveau_groupe) {
        snprintf(ligne, sizeof ligne, "%s:x:%ld:\n", nom, gid);
        if (ajoute("/etc/group", ligne)) { perror("/etc/group"); goto fin; }
    }
    snprintf(ligne, sizeof ligne, "%s:x:%ld:%ld:%s:%s:%s\n", nom, uid, gid, commentaire, dossier, shell);
    if (ajoute("/etc/passwd", ligne)) { perror("/etc/passwd"); goto fin; }
    if (chown(dossier, uid, gid)) { perror(dossier); goto fin; }
    printf("compte %s cree (uid %ld, gid %ld, %s), verrouille : passwd %s\n", nom, uid, gid, dossier, nom);
    rendu = 0;
fin:
    unlink(VERROU);
    return rendu;
}
