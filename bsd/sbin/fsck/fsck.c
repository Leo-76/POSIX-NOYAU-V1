/* fsck [-n|-y] peripherique|fichier : verifie, et avec -y repare, un systeme de fichiers de /disque.
   Passes : blocs des fichiers, entrees des dossiers, inodes hors d'atteinte, liens, carte des blocs.
   Codes : 0 sain, 1 defauts tous corriges, 4 defauts laisses, 8 verification impossible. */
#include "libc.h"
#include <ospfs.h>

#define N OSPFS_INODES
#define PAR_BLOC (OSPFS_BLOC / sizeof(struct ospfs_entree))

static int fd, repare, trouves, laisses;
static struct ospfs_super super;
static struct ospfs_inode table[N];
static unsigned char vu[OSPFS_NB_CARTE * OSPFS_BLOC], atteint[N];
static unsigned liens[N];

static void mort(const char *m) { dprintf(2, "fsck: %s\n", m); exit(8); }
static void bloc(unsigned b, void *d, int ecriture)
{
    if (lseek(fd, (off_t)b * OSPFS_BLOC, SEEK_SET) < 0 ||
        (ecriture ? write(fd, d, OSPFS_BLOC) : read(fd, d, OSPFS_BLOC)) != OSPFS_BLOC)
        mort(ecriture ? "ecriture impossible (disque monte ?)" : "lecture impossible");
}
/* un defaut ; rend 1 s'il faut le corriger */
static int defaut(const char *quoi, int n, unsigned v)
{
    printf("inode %d : %s (%u)%s\n", OSPFS_BASE + n + 1, quoi, v, repare ? ", corrige" : "");
    trouves++;
    if (!repare) laisses++;
    return repare;
}
static int rang(unsigned ino) { return ino > OSPFS_BASE && ino <= OSPFS_BASE + N ? (int)(ino - OSPFS_BASE - 1) : -1; }
static int repertoire(int n) { return (table[n].mode & S_IFMT) == S_IFDIR; }
static int pris(const unsigned char *c, unsigned b) { return c[b / 8] >> (b % 8) & 1; }
static void prend(unsigned char *c, unsigned b) { c[b / 8] |= 1 << (b % 8); }

static unsigned alloue_bloc(void)
{
    for (unsigned b = OSPFS_DONNEES; b < super.blocs; b++)
        if (!pris(vu, b)) { prend(vu, b); static unsigned char z[OSPFS_BLOC]; memset(z, 0, sizeof z); bloc(b, z, 1); return b; }
    return 0;
}

/* passe 1 : pointeurs hors du disque ou partages */
static int bon_bloc(unsigned b) { return b >= OSPFS_DONNEES && b < super.blocs; }
static void passe_blocs(void)
{
    static unsigned t[OSPFS_BLOC / sizeof(unsigned)];
    for (int n = 0; n < N; n++) {
        struct ospfs_inode *i = &table[n];
        if (!i->mode || !i->indirect) continue;
        if (!bon_bloc(i->indirect) || pris(vu, i->indirect)) {
            if (defaut("bloc d'indirection hors du disque ou deja pris", n, i->indirect)) i->indirect = 0;
            continue;
        }
        prend(vu, i->indirect);
        bloc(i->indirect, t, 0);
        int change = 0;
        for (int k = 0; k < OSPFS_PAR_FICHIER; k++) {
            if (!t[k]) continue;
            if (!bon_bloc(t[k]) || pris(vu, t[k])) {
                if (defaut("bloc hors du disque ou deja pris", n, t[k])) t[k] = 0, change = 1;
            } else prend(vu, t[k]);
        }
        if (change) bloc(i->indirect, t, 1);
    }
}

/* le bloc numero k du dossier n, 0 s'il manque */
static unsigned bloc_de(int n, unsigned k)
{
    static unsigned t[OSPFS_BLOC / sizeof(unsigned)];
    if (!bon_bloc(table[n].indirect) || k >= OSPFS_PAR_FICHIER) return 0;
    bloc(table[n].indirect, t, 0);
    return bon_bloc(t[k]) ? t[k] : 0;
}

/* passe 2 : parcours depuis un dossier ; entrees fausses effacees, liens comptes */
static void parcourt(int n, int pere, int profondeur)
{
    atteint[n] = 1;
    int points = 0;
    for (unsigned k = 0; k * OSPFS_BLOC < table[n].size && k < OSPFS_PAR_FICHIER; k++) {
        struct ospfs_entree e[PAR_BLOC];
        unsigned b = bloc_de(n, k);
        if (!b) continue;
        bloc(b, e, 0);
        int change = 0;
        for (unsigned i = 0; i < PAR_BLOC && k * OSPFS_BLOC + i * sizeof *e < table[n].size; i++) {
            if (!e[i].ino) continue;
            e[i].nom[sizeof e[i].nom - 1] = 0;
            int c = rang(e[i].ino), point = !strcmp(e[i].nom, "."), deux = !strcmp(e[i].nom, "..");
            if (c < 0 || !table[c].mode) {
                if (!point && !deux && defaut("entree vers un inode libre", n, e[i].ino)) e[i].ino = 0, change = 1;
                continue;
            }
            if (point || deux) {
                int veut = point ? n : pere;
                points |= point ? 1 : 2;
                if (c != veut && defaut(point ? "\".\" faux" : "\"..\" faux", n, e[i].ino))
                    e[i].ino = OSPFS_BASE + veut + 1, c = veut, change = 1;
                liens[c]++;
                continue;
            }
            if (repertoire(c) && atteint[c]) {
                if (defaut("second nom d'un dossier", n, e[i].ino)) e[i].ino = 0, change = 1; else liens[c]++;
                continue;
            }
            liens[c]++;
            atteint[c] = 1;
            if (repertoire(c)) {
                if (profondeur < 64) parcourt(c, n, profondeur + 1);
                else mort("arborescence trop profonde");
            }
        }
        if (change) bloc(b, e, 1);
    }
    if (points != 3) { defaut("dossier sans \".\" ou \"..\"", n, points); if (repare) laisses++; }
}

/* ajoute une entree a la racine */
static int rattache(int c)
{
    char nom[32];
    snprintf(nom, sizeof nom, "orphelin.%d", OSPFS_BASE + c + 1);
    for (unsigned long o = 0; o < OSPFS_PAR_FICHIER * (unsigned long)OSPFS_BLOC; o += sizeof(struct ospfs_entree)) {
        unsigned k = o / OSPFS_BLOC, i = o % OSPFS_BLOC / sizeof(struct ospfs_entree), b = bloc_de(0, k);
        if (!b) {
            static unsigned t[OSPFS_BLOC / sizeof(unsigned)];
            if (!table[0].indirect || !(b = alloue_bloc())) return 0;
            bloc(table[0].indirect, t, 0); t[k] = b; bloc(table[0].indirect, t, 1);
        }
        struct ospfs_entree e[PAR_BLOC];
        bloc(b, e, 0);
        if (o < table[0].size && e[i].ino) continue;
        memset(&e[i], 0, sizeof e[i]);
        e[i].ino = OSPFS_BASE + c + 1;
        strlcpy(e[i].nom, nom, sizeof e[i].nom);
        bloc(b, e, 1);
        if (o >= table[0].size) table[0].size = o + sizeof *e;
        return 1;
    }
    return 0;
}

/* passe 3 : un inode occupe que rien ne designe est rattache a la racine, sous le nom orphelin.N.
   Les dossiers passent d'abord : leur contenu est alors retrouve avec eux. */
static void passe_orphelins(void)
{
    for (int tour = 0; tour < 2; tour++)
        for (int n = 1; n < N; n++) {
            if (!table[n].mode || atteint[n] || (!tour && !repertoire(n))) continue;
            if (!defaut("hors d'atteinte depuis la racine", n, table[n].nlink)) continue;
            if (!rattache(n)) { laisses++; continue; }
            liens[n]++; atteint[n] = 1;
            if (repertoire(n)) parcourt(n, 0, 1);
        }
}

int main(int ac, char **av)
{
    int c;
    while ((c = getopt(ac, av, "ny")) != -1) {
        if (c == 'y') repare = 1;
        else if (c == 'n') repare = 0;
        else goto usage;
    }
    if (ac - optind != 1) goto usage;
    if ((fd = open(av[optind], repare ? O_RDWR : O_RDONLY)) < 0) mort(strerror(errno));
    static unsigned char b[OSPFS_NB_TABLE * OSPFS_BLOC], carte[OSPFS_NB_CARTE * OSPFS_BLOC];
    bloc(0, b, 0);
    memcpy(&super, b, sizeof super);
    if (memcmp(super.magie, OSPFS_MAGIE, 8) || super.base != OSPFS_BASE || super.blocs <= OSPFS_DONNEES ||
        super.blocs > sizeof carte * 8) mort("superbloc : pas un systeme de fichiers de /disque");
    for (int i = 0; i < OSPFS_NB_TABLE; i++) bloc(OSPFS_TABLE + i, b + i * OSPFS_BLOC, 0);
    memcpy(table, b, sizeof table);
    for (int i = 0; i < OSPFS_NB_CARTE; i++) bloc(OSPFS_CARTE + i, carte + i * OSPFS_BLOC, 0);
    if (!table[0].mode || !repertoire(0)) mort("la racine n'est pas un dossier");
    for (unsigned n = 0; n < OSPFS_DONNEES; n++) prend(vu, n);

    passe_blocs();
    parcourt(0, 0, 0);
    passe_orphelins();
    for (int n = 0; n < N; n++)
        if (table[n].mode && atteint[n] && table[n].nlink != liens[n] &&
            defaut("nombre de liens faux", n, table[n].nlink)) table[n].nlink = liens[n];
    unsigned faux = 0;
    for (unsigned n = 0; n < super.blocs; n++) faux += pris(vu, n) != pris(carte, n);
    if (faux) {
        printf("carte des blocs : %u marque(s) fausse(s)%s\n", faux, repare ? ", corrigee" : "");
        trouves++;
        if (!repare) laisses++;
    }
    if (repare && trouves) {
        memset(b, 0, sizeof b);
        memcpy(b, table, sizeof table);
        for (int i = 0; i < OSPFS_NB_TABLE; i++) bloc(OSPFS_TABLE + i, b + i * OSPFS_BLOC, 1);
        for (int i = 0; i < OSPFS_NB_CARTE; i++) bloc(OSPFS_CARTE + i, vu + i * OSPFS_BLOC, 1);
        if (close(fd)) mort("ecriture impossible");
    }
    printf("fsck : %d defaut(s), %d laisse(s)\n", trouves, laisses);
    return laisses ? 4 : trouves ? 1 : 0;
usage:
    dprintf(2, "usage: fsck [-n|-y] peripherique|fichier\n");
    return 8;
}
