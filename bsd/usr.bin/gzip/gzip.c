/* gzip [-cdfklqtv] [-1..-9] [fichier...], gunzip : format gzip (RFC 1952) autour de deflate.c */
#include "libc.h"
#include <codec.h>
#include "deflate.h"

static int decompresser, sur_sortie, forcer, garder, tester, lister, bavard, niveau = 6;
static int fe, fs;                              /* fs < 0 : on jette la sortie */
static unsigned crc;
static unsigned long octets_entres, octets_sortis;
static unsigned char tampon[4096];
static long pt, nt;

long gz_entree(unsigned char *t, long n)
{
    ssize_t k = read(fe, t, n);
    if (k > 0) crc = crc32_ajoute(crc, t, k), octets_entres += k;
    return k;
}
static int ecrit(int fd, const unsigned char *t, long n)
{
    while (n > 0) {
        ssize_t k = write(fd, t, n);
        if (k <= 0) return -1;
        t += k; n -= k;
    }
    return 0;
}
int gz_sortie(const unsigned char *t, long n)
{
    if (decompresser) crc = crc32_ajoute(crc, t, n);
    octets_sortis += n;
    return fs < 0 ? 0 : ecrit(fs, t, n);
}
static int octet(void)
{
    if (pt == nt) {
        nt = read(fe, tampon, sizeof tampon);
        pt = 0;
        if (nt <= 0) { nt = 0; return -1; }
    }
    octets_entres++;
    return tampon[pt++];
}

static int message(const char *nom, const char *m) { dprintf(2, "gzip: %s : %s\n", nom, m); return 1; }

static int comprime(const char *nom, long date)
{
    unsigned char e[10] = { 31, 139, 8, 0, date, date >> 8, date >> 16, date >> 24, niveau == 9 ? 2 : niveau == 1 ? 4 : 0, 3 };
    if (nom) e[3] = 8;
    if (ecrit(fs, e, 10) || (nom && ecrit(fs, (const unsigned char *)nom, strlen(nom) + 1))) return -1;
    octets_sortis = 10 + (nom ? strlen(nom) + 1 : 0);
    crc = 0; octets_entres = 0;
    if (deflate_flux(niveau)) return -1;
    unsigned long n = octets_entres;
    unsigned char q[8] = { crc, crc >> 8, crc >> 16, crc >> 24, n, n >> 8, n >> 16, n >> 24 };
    octets_sortis += 8;
    return ecrit(fs, q, 8);
}

/* un ou plusieurs membres bout a bout ; rend 0, ou 1 apres un message */
static int decomprime(const char *nom)
{
    unsigned long sortis = 0;
    for (int membre = 0; ; membre++) {
        int c = octet();
        if (c < 0 && membre) break;
        if (c != 31 || octet() != 139 || octet() != 8) {
            if (!membre) return message(nom, "ce n'est pas un fichier gzip");
            message(nom, "octets ignores apres le dernier membre");
            break;
        }
        int drap = octet();
        if (drap < 0 || drap & 0xE0) return message(nom, "drapeaux inconnus");
        for (int i = 0; i < 6; i++) octet();
        if (drap & 4) { int n = octet(); n |= octet() << 8; while (n-- > 0 && octet() >= 0) { } }
        if (drap & 8) while (octet() > 0) { }
        if (drap & 16) while (octet() > 0) { }
        if (drap & 2) octet(), octet();
        crc = 0; octets_sortis = 0;
        int r = inflate_flux(octet);
        if (r) return message(nom, r == -2 ? "ecriture impossible" : "donnees incorrectes ou tronquees");
        unsigned long v[2] = { 0, 0 };
        for (int i = 0; i < 8; i++) {
            c = octet();
            if (c < 0) return message(nom, "fichier tronque");
            v[i / 4] |= (unsigned long)c << 8 * (i % 4);
        }
        if (v[0] != crc) return message(nom, "somme CRC fausse");
        if (v[1] != (octets_sortis & 0xFFFFFFFFUL)) return message(nom, "longueur fausse");
        sortis += octets_sortis;
    }
    octets_sortis = sortis;
    return 0;
}

static unsigned long gain(unsigned long plein, unsigned long court) { return plein > court ? (plein - court) * 100 / plein : 0; }

static int liste(const char *nom)
{
    unsigned char q[4];
    off_t n = lseek(fe, -4, SEEK_END);
    if (n < 14 || read(fe, q, 4) != 4) return message(nom, "trop court");
    unsigned long plein = q[0] | q[1] << 8 | q[2] << 16 | (unsigned long)q[3] << 24, court = n + 4;
    printf("%10lu %10lu %3lu%% %s\n", court, plein, gain(plein, court), nom);
    return 0;
}

static int traite(const char *nom)
{
    int entree_std = !strcmp(nom, "-");
    struct stat s;
    pt = nt = 0; octets_entres = 0;
    if (entree_std) {
        fe = 0;
        if (!decompresser && !forcer && isatty(1)) return message("sortie", "un terminal (-f pour forcer)");
        if (lister) return message(nom, "-l demande un fichier");
        fs = tester ? -1 : 1;
        if (decompresser) return decomprime("(entree)");
        return comprime(NULL, 0) ? message("(entree)", "echec") : 0;
    }
    char but[PATH_MAX];
    size_t l = strlen(nom);
    int suffixe = l > 3 && !strcmp(nom + l - 3, ".gz");
    if (lstat(nom, &s)) return message(nom, strerror(errno));
    if (S_ISLNK(s.st_mode) && !sur_sortie && !tester && !lister && !forcer) return message(nom, "lien symbolique, laisse");
    if (stat(nom, &s)) return message(nom, strerror(errno));
    if (!S_ISREG(s.st_mode)) return message(nom, "pas un fichier ordinaire");
    if ((fe = open(nom, O_RDONLY)) < 0) return message(nom, strerror(errno));
    int r = 1;
    if (lister) { r = liste(nom); close(fe); return r; }
    if (tester) {
        fs = -1;
        r = decomprime(nom);
        if (!r && bavard) dprintf(2, "%s : correct\n", nom);
        close(fe);
        return r;
    }
    if (sur_sortie) fs = 1;
    else {
        if (decompresser ? !suffixe : suffixe && !forcer) {
            close(fe);
            return message(nom, decompresser ? "suffixe .gz attendu" : "a deja le suffixe .gz, laisse");
        }
        if (decompresser) snprintf(but, sizeof but, "%.*s", (int)l - 3, nom);
        else if (snprintf(but, sizeof but, "%s.gz", nom) >= (int)sizeof but) { close(fe); return message(nom, "nom trop long"); }
        if (forcer) unlink(but);
        if ((fs = open(but, O_WRONLY | O_CREAT | O_EXCL, 0600)) < 0) { close(fe); return message(but, strerror(errno)); }
    }
    const char *base = strrchr(nom, '/');
    r = decompresser ? decomprime(nom) : comprime(base ? base + 1 : nom, s.st_mtime) ? message(nom, "echec") : 0;
    close(fe);
    if (!sur_sortie) {
        if (!r) {
            fchmod(fs, s.st_mode & 07777);
            if (!geteuid()) chown(but, s.st_uid, s.st_gid);
        }
        if (close(fs) && !r) r = message(but, strerror(errno));
        if (r) unlink(but);
        else {
            utime(but, &(struct utimbuf){ s.st_atime, s.st_mtime });
            if (!garder && unlink(nom)) r = message(nom, strerror(errno));
        }
    }
    if (!r && bavard) {
        unsigned long plein = decompresser ? octets_sortis : octets_entres, court = decompresser ? (unsigned long)s.st_size : octets_sortis;
        dprintf(2, "%s : gain %lu %%\n", nom, gain(plein, court));
    }
    return r;
}

int main(int ac, char **av)
{
    const char *moi = strrchr(av[0], '/');
    moi = moi ? moi + 1 : av[0];
    if (!strcmp(moi, "gunzip")) decompresser = 1;
    int c;
    while ((c = getopt(ac, av, "cdfklqtv123456789")) != -1) {
        if (c == 'c') sur_sortie = 1;
        else if (c == 'd') decompresser = 1;
        else if (c == 'f') forcer = 1;
        else if (c == 'k') garder = 1;
        else if (c == 'l') lister = 1;
        else if (c == 't') tester = decompresser = 1;
        else if (c == 'v') bavard = 1;
        else if (c >= '1' && c <= '9') niveau = c - '0';
        else if (c != 'q') { dprintf(2, "usage: gzip [-cdfklqtv] [-1..-9] [fichier...]\n"); return 1; }
    }
    if (lister) printf("%10s %10s gain nom\n", "comprime", "origine");
    fflush(stdout);
    int r = 0;
    if (optind == ac) r = traite("-");
    else for (int i = optind; i < ac; i++) r |= traite(av[i]);
    fflush(stdout);
    return r;
}
