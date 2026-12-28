/* creation, montage et verification du systeme de fichiers */
#include "disques.h"

static const char *qui, *support;
static int fd;
static struct ospfs_super super;
static unsigned char carte[OSPFS_NB_CARTE * OSPFS_BLOC];
static struct ospfs_inode table[OSPFS_INODES];

static int echec(const char *m)
{
    dprintf(2, "%s: %s : %s\n", qui, support, m);
    return 2;
}
static int bloc(unsigned b, void *d, int ecriture)
{
    if (lseek(fd, (off_t)b * OSPFS_BLOC, SEEK_SET) < 0) return -1;
    ssize_t n = ecriture ? write(fd, d, OSPFS_BLOC) : read(fd, d, OSPFS_BLOC);
    return n == OSPFS_BLOC ? 0 : -1;
}
static int ouvre(const char *nom, int chemin_mode)
{
    static unsigned char b[OSPFS_BLOC];
    support = nom;
    if ((fd = open(nom, chemin_mode)) < 0) return echec(strerror(errno));
    if (bloc(0, b, 0)) return echec("lecture impossible");
    memcpy(&super, b, sizeof super);
    if (memcmp(super.magie, OSPFS_MAGIE, 8) || super.base != OSPFS_BASE || super.blocs <= OSPFS_DONNEES
        || super.blocs > sizeof carte * 8) return echec("pas un systeme de fichiers de /disque");
    for (int i = 0; i < OSPFS_NB_CARTE; i++) if (bloc(OSPFS_CARTE + i, carte + i * OSPFS_BLOC, 0)) return echec("carte illisible");
    for (int i = 0; i < OSPFS_NB_TABLE; i++) {
        if (bloc(OSPFS_TABLE + i, b, 0)) return echec("table des inodes illisible");
        size_t o = i * OSPFS_BLOC, n = sizeof table > o ? sizeof table - o : 0;
        memcpy((char *)table + o, b, n > OSPFS_BLOC ? OSPFS_BLOC : n);
    }
    return 0;
}
static int pris(unsigned b) { return carte[b / 8] >> (b % 8) & 1; }

/* les blocs d'un fichier : 0 pour un trou */
static int blocs_de(int n, unsigned t[OSPFS_PAR_FICHIER])
{
    memset(t, 0, OSPFS_BLOC / 2);
    unsigned b = table[n].indirect;
    if (!b) return 0;
    if (b < OSPFS_DONNEES || b >= super.blocs) return -1;
    static unsigned char z[OSPFS_BLOC];
    if (bloc(b, z, 0)) return -1;
    memcpy(t, z, OSPFS_PAR_FICHIER * sizeof *t);
    return 0;
}
/* appelle f pour chaque entree du repertoire n */
static void entrees(int n, void (*f)(int rep, const struct ospfs_entree *, void *), void *x)
{
    unsigned t[OSPFS_PAR_FICHIER];
    static unsigned char z[OSPFS_BLOC];
    if (blocs_de(n, t)) return;
    for (unsigned long o = 0; o < table[n].size && o / OSPFS_BLOC < OSPFS_PAR_FICHIER; o += OSPFS_BLOC) {
        unsigned b = t[o / OSPFS_BLOC];
        if (b < OSPFS_DONNEES || b >= super.blocs || bloc(b, z, 0)) continue;
        struct ospfs_entree e[OSPFS_BLOC / sizeof(struct ospfs_entree)];
        memcpy(e, z, sizeof e);
        for (size_t i = 0; i < sizeof e / sizeof *e && o + i * sizeof *e < table[n].size; i++)
            if (e[i].ino) { e[i].nom[sizeof e[i].nom - 1] = 0; f(n, &e[i], x); }
    }
}
static int repertoire(int n) { return (table[n].mode & S_IFMT) == S_IFDIR; }
/* le rang dans la table d'un numero d'inode, ou -1 */
static int rang(unsigned ino) { return ino > OSPFS_BASE && ino <= OSPFS_BASE + OSPFS_INODES ? (int)(ino - OSPFS_BASE - 1) : -1; }

COMMANDE(mkfs)
{
    int force = 0, i = 1;
    qui = "mkfs";
    if (i < ac && !strcmp(av[i], "-f")) force = 1, i++;
    if (ac - i < 1 || ac - i > 2) { dprintf(2, "usage: mkfs [-f] peripherique|fichier [blocs]\n"); return 2; }
    support = av[i];
    unsigned long blocs = ac - i == 2 ? strtoul(av[i + 1], NULL, 10) : 0;
    if ((fd = open(support, O_RDWR | (blocs ? O_CREAT : 0), 0644)) < 0) return echec(strerror(errno));
    if (!blocs) { off_t n = lseek(fd, 0, SEEK_END); blocs = n > 0 ? n / OSPFS_BLOC : 0; }
    if (!blocs) {                                        /* un peripherique n'annonce pas sa taille : on la cherche */
        static unsigned char z[OSPFS_BLOC];
        unsigned long bas = 0, haut = sizeof carte * 8;
        while (bas < haut) { unsigned long m = (bas + haut + 1) / 2; if (bloc(m - 1, z, 0)) haut = m - 1; else bas = m; }
        blocs = bas;
    }
    if (blocs > sizeof carte * 8) blocs = sizeof carte * 8;
    if (blocs < OSPFS_DONNEES + 8) return echec("trop petit (15 blocs de 4 Ko au moins)");
    static unsigned char z[OSPFS_BLOC];
    if (!force && !bloc(0, z, 0))
        for (int k = 0; k < OSPFS_BLOC; k++) if (z[k]) return echec("contient deja quelque chose ; -f pour l'effacer");
    memset(z, 0, sizeof z);
    for (unsigned b = 0; b < OSPFS_DONNEES; b++) if (bloc(b, z, 1)) return echec("ecriture impossible");
    /* la racine : son bloc de donnees, puis son bloc d'indirection */
    unsigned donnees = OSPFS_DONNEES, indirect = OSPFS_DONNEES + 1;
    memset(z, 0, sizeof z);
    struct ospfs_entree e[2] = { { OSPFS_BASE + 1, "." }, { OSPFS_BASE + 1, ".." } };
    memcpy(z, e, sizeof e);
    if (bloc(donnees, z, 1)) return echec("ecriture impossible");
    memset(z, 0, sizeof z);
    memcpy(z, &donnees, sizeof donnees);
    if (bloc(indirect, z, 1)) return echec("ecriture impossible");
    memset(z, 0, sizeof z);                              /* la carte : gestion, donnees et indirection */
    for (unsigned b = 0; b <= indirect; b++) z[b / 8] |= 1 << (b % 8);
    if (bloc(OSPFS_CARTE, z, 1)) return echec("ecriture impossible");
    struct ospfs_inode r = { .mode = S_IFDIR | 0755, .nlink = 2, .indirect = indirect, .size = sizeof e };
    r.atime = r.mtime = r.ctime = time(NULL);
    memset(z, 0, sizeof z);
    memcpy(z, &r, sizeof r);
    if (bloc(OSPFS_TABLE, z, 1)) return echec("ecriture impossible");
    struct ospfs_super s = { OSPFS_MAGIE, (unsigned)blocs, OSPFS_BASE };
    memset(z, 0, sizeof z);
    memcpy(z, &s, sizeof s);
    if (bloc(0, z, 1) || close(fd)) return echec("ecriture impossible");
    printf("%s : %lu blocs de 4 Ko, %d inodes\n", support, blocs, OSPFS_INODES);
    return 0;
}
COMMANDE(mount)
{
    (void)av;
    if (ac > 1) { dprintf(2, "usage: mount\n"); return 2; }
    if (syscall(SYS_mount, 0, 0, 0)) { perror("mount"); return 1; }
    return 0;
}
COMMANDE(umount)
{
    (void)av;
    if (ac > 1) { dprintf(2, "usage: umount\n"); return 2; }
    if (syscall(SYS_umount, 0, 0, 0)) { perror("umount"); return 1; }
    return 0;
}
COMMANDE(mknod)
{
    mode_t mode = 0;
    unsigned dev = 0;
    if (ac == 3 && !strcmp(av[2], "p")) mode = S_IFIFO;
    else if (ac == 4 && !strcmp(av[2], "c")) mode = S_IFCHR, dev = strtoul(av[3], NULL, 10);
    else { dprintf(2, "usage: mknod nom p | mknod nom c numero\n"); return 2; }
    if (syscall(SYS_mknod, (long)av[1], mode | 0666, dev)) { perror("mknod"); return 1; }
    return 0;
}

/* icheck : chaque bloc sert au plus une fois et la carte le sait ; -s refait la carte */
static unsigned char vu[OSPFS_NB_CARTE * OSPFS_BLOC];
static int defauts;
static void compte(unsigned b, int n)
{
    if (b < OSPFS_DONNEES || b >= super.blocs) { printf("inode %d : bloc %u hors du disque\n", OSPFS_BASE + n + 1, b); defauts++; return; }
    if (vu[b / 8] >> (b % 8) & 1) { printf("inode %d : bloc %u deja pris\n", OSPFS_BASE + n + 1, b); defauts++; }
    vu[b / 8] |= 1 << (b % 8);
}
COMMANDE(icheck)
{
    int refait = ac > 1 && !strcmp(av[1], "-s"), r, fichiers = 0;
    unsigned blocs = 0;
    qui = "icheck";
    if (ac != 2 + refait) { dprintf(2, "usage: icheck [-s] peripherique|fichier\n"); return 2; }
    if ((r = ouvre(av[1 + refait], refait ? O_RDWR : O_RDONLY))) return r;
    for (unsigned b = 0; b < OSPFS_DONNEES; b++) vu[b / 8] |= 1 << (b % 8);
    for (int n = 0; n < OSPFS_INODES; n++) {
        if (!table[n].mode) continue;
        unsigned t[OSPFS_PAR_FICHIER];
        fichiers++;
        if (table[n].indirect) compte(table[n].indirect, n), blocs++;
        if (blocs_de(n, t)) { printf("inode %d : bloc d'indirection illisible\n", OSPFS_BASE + n + 1); defauts++; continue; }
        for (int k = 0; k < OSPFS_PAR_FICHIER; k++) if (t[k]) compte(t[k], n), blocs++;
    }
    unsigned manquants = 0, perdus = 0;
    for (unsigned b = 0; b < super.blocs; b++) {
        int utile = vu[b / 8] >> (b % 8) & 1;
        if (utile && !pris(b)) manquants++;
        if (!utile && pris(b)) perdus++;
    }
    printf("%d inodes, %u blocs utilises ; %u marques libres a tort, %u perdus\n", fichiers, blocs, manquants, perdus);
    if (refait && (manquants || perdus)) {
        for (int i = 0; i < OSPFS_NB_CARTE; i++) if (bloc(OSPFS_CARTE + i, vu + i * OSPFS_BLOC, 1)) return echec("ecriture impossible (disque monte ?)");
        puts("carte refaite");
        manquants = perdus = 0;
    }
    return defauts || manquants || perdus;
}

/* dcheck : le nombre de liens de chaque inode egale le nombre d'entrees qui le designent */
static unsigned liens[OSPFS_INODES];
static void compte_entree(int rep, const struct ospfs_entree *e, void *x)
{
    (void)x;
    int n = rang(e->ino);
    if (n < 0 || !table[n].mode) { printf("repertoire %d : \"%s\" designe l'inode libre %u\n", OSPFS_BASE + rep + 1, e->nom, e->ino); defauts++; }
    else liens[n]++;
}
COMMANDE(dcheck)
{
    int r;
    qui = "dcheck";
    if (ac != 2) { dprintf(2, "usage: dcheck peripherique|fichier\n"); return 2; }
    if ((r = ouvre(av[1], O_RDONLY))) return r;
    for (int n = 0; n < OSPFS_INODES; n++) if (table[n].mode && repertoire(n)) entrees(n, compte_entree, NULL);
    for (int n = 0; n < OSPFS_INODES; n++)
        if (table[n].mode && liens[n] != table[n].nlink) {
            printf("inode %d : %u lien(s) annonce(s), %u entree(s)\n", OSPFS_BASE + n + 1, table[n].nlink, liens[n]);
            defauts++;
        }
    printf("%d defaut(s)\n", defauts);
    return !!defauts;
}

/* ncheck : le nom de chaque inode, en descendant depuis la racine */
static char vus[OSPFS_INODES];
struct chemin { char t[1024]; unsigned cherche; int profondeur; };
static void nomme(int rep, const struct ospfs_entree *e, void *x)
{
    (void)rep;
    struct chemin *c = x;
    int n = rang(e->ino);
    if (n < 0 || !table[n].mode || !strcmp(e->nom, ".") || !strcmp(e->nom, "..")) return;
    size_t l = strlen(c->t);
    snprintf(c->t + l, sizeof c->t - l, "/%s", e->nom);
    if (!c->cherche || c->cherche == e->ino) printf("%u\t%s%s\n", e->ino, c->t, repertoire(n) ? "/" : "");
    if (repertoire(n) && !vus[n] && c->profondeur < 16) { vus[n] = 1; c->profondeur++; entrees(n, nomme, c); c->profondeur--; }
    c->t[l] = 0;
}
COMMANDE(ncheck)
{
    static struct chemin c;
    int r, i = 1;
    qui = "ncheck";
    if (ac == 4 && !strcmp(av[1], "-i")) c.cherche = strtoul(av[2], NULL, 10), i = 3;
    else if (ac != 2) { dprintf(2, "usage: ncheck [-i inode] peripherique|fichier\n"); return 2; }
    if ((r = ouvre(av[i], O_RDONLY))) return r;
    vus[0] = 1;
    entrees(0, nomme, &c);
    return 0;
}
COMMANDE(clri)
{
    int r;
    qui = "clri";
    if (ac < 3) { dprintf(2, "usage: clri peripherique|fichier inode ...\n"); return 2; }
    if ((r = ouvre(av[1], O_RDWR))) return r;
    for (int i = 2; i < ac; i++) {
        int n = rang(strtoul(av[i], NULL, 10));
        if (n <= 0) { dprintf(2, "clri: %s : numero refuse\n", av[i]); return 2; }
        unsigned b = OSPFS_TABLE + n * sizeof *table / OSPFS_BLOC;
        static unsigned char z[OSPFS_BLOC];
        if (bloc(b, z, 0)) return echec("lecture impossible");
        memset(z + n * sizeof *table % OSPFS_BLOC, 0, sizeof *table);
        if (bloc(b, z, 1)) return echec("ecriture impossible (disque monte ?)");
    }
    return 0;
}
