/* chiffre -c|-d [-p fichier_de_phrase] entree sortie
   Format : "CHF1", tours (4 octets, poids faible d'abord), sel (16), nonce (12), texte chiffre, etiquette (16).
   Cle : PBKDF2-HMAC-SHA-256 de la phrase ; chiffrement ChaCha20-Poly1305, l'en-tete etant authentifie.
   Outil pedagogique, non audite. Sans source d'alea (getentropy), il refuse de chiffrer. */
#include <libc.h>
#include <unistd.h>
#include <crypto.h>
#include <auth.h>

#define ENTETE 36
#define TOURS 20000
#define TOURS_MAX 1000000
static int echec(const char *s, const char *pourquoi) { dprintf(2, "chiffre: %s : %s\n", s, pourquoi); return 1; }
static unsigned char *lit_tout(const char *f, size_t *taille)
{
    int fd = open(f, O_RDONLY);
    if (fd < 0) return NULL;
    size_t n = 0, cap = 4096; unsigned char *d = malloc(cap); ssize_t k = -1;
    while (d && (k = read(fd, d + n, cap - n)) > 0)
        if ((n += k) == cap) { unsigned char *e = realloc(d, cap *= 2); if (!e) free(d); d = e; }
    close(fd);
    if (!d || k < 0) return NULL;
    *taille = n;
    return d;
}
static int phrase(const char *fichier, int chiffre, char *p, size_t max)
{
    if (fichier) {
        FILE *f = fopen(fichier, "r");
        if (!f) return -1;
        if (!fgets(p, max, f)) p[0] = 0;
        fclose(f);
        p[strcspn(p, "\n")] = 0;
    } else {
        if (lit_secret("Phrase secrete : ", p, max)) return -1;
        if (chiffre) {
            char q[256];
            if (lit_secret("Encore : ", q, sizeof q)) return -1;
            int differe = strcmp(p, q) != 0;
            efface_secret(q, sizeof q);
            if (differe) return -1;
        }
    }
    return p[0] ? 0 : -1;
}
static int ecrit_neuf(const char *f, const void *d, size_t n)
{
    int fd = open(f, O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (fd < 0) return echec(f, strerror(errno));
    for (size_t i = 0; i < n; ) {
        ssize_t k = write(fd, (const char *)d + i, n - i);
        if (k <= 0) { close(fd); unlink(f); return echec(f, "ecriture impossible"); }
        i += k;
    }
    close(fd);
    return 0;
}
int main(int ac, char **av)
{
    int mode = 0, i = 1; const char *fp = NULL;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "-c")) mode = 'c';
        else if (!strcmp(av[i], "-d")) mode = 'd';
        else if (!strcmp(av[i], "-p") && i + 1 < ac) fp = av[++i];
        else break;
    }
    if (!mode || ac - i != 2) { dprintf(2, "usage: chiffre -c|-d [-p fichier_de_phrase] entree sortie\n"); return 2; }
    size_t n; unsigned char *d = lit_tout(av[i], &n);
    if (!d) return echec(av[i], "lecture impossible");
    unsigned char h[ENTETE], cle[32]; char p[256];
    uint32_t tours = TOURS;
    if (mode == 'c') {
        memcpy(h, "CHF1", 4);
        for (int k = 0; k < 4; k++) h[4 + k] = tours >> (8 * k);
        if (getentropy(h + 8, 28)) return echec("alea", "pas encore assez d'evenements (tapez quelques lignes), rien n'est chiffre");
    } else {
        if (n < ENTETE + 16 || memcmp(d, "CHF1", 4)) return echec(av[i], "ce n'est pas un fichier chiffre");
        memcpy(h, d, ENTETE);
        tours = h[4] | h[5] << 8 | (uint32_t)h[6] << 16 | (uint32_t)h[7] << 24;
        if (!tours || tours > TOURS_MAX) return echec(av[i], "en-tete refuse");
    }
    if (phrase(fp, mode == 'c', p, sizeof p)) return echec("phrase", "vide, illisible ou differente");
    pbkdf2_sha256(p, strlen(p), h + 8, 16, tours, cle, 32);
    efface_secret(p, sizeof p);
    int r;
    if (mode == 'c') {
        unsigned char *s = malloc(ENTETE + n + 16);
        if (!s) return echec(av[i], "memoire");
        memcpy(s, h, ENTETE); memcpy(s + ENTETE, d, n);
        aead_chiffre(cle, h + 24, h, ENTETE, s + ENTETE, n, s + ENTETE + n);
        r = ecrit_neuf(av[i + 1], s, ENTETE + n + 16);
    } else {
        size_t m = n - ENTETE - 16;
        if (aead_dechiffre(cle, h + 24, h, ENTETE, d + ENTETE, m, d + ENTETE + m)) r = echec(av[i], "phrase fausse ou fichier modifie");
        else r = ecrit_neuf(av[i + 1], d + ENTETE, m);
    }
    efface_secret(cle, sizeof cle);
    return r;
}
