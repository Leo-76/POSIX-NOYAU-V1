/* sshd : serveur SSH (RFC 4251 a 4254), ecrit pour ce systeme, a but pedagogique : non audite.
   Un seul choix a chaque etape : curve25519-sha256, cle d'hote ssh-ed25519, chacha20-poly1305@openssh.com.
   Connexion de root par cle publique seulement (/etc/ssh/authorized_keys, lignes ssh-ed25519) : sans ce
   fichier, sshd ne demarre pas. Cle d'hote : /etc/ssh/cle_hote (32 octets), sinon tiree a chaque demarrage.
   Une session par connexion ; pas de mot de passe, pas de transfert de ports, pas de nouvel echange de cles.
   usage : sshd [-p port] */
#include <crypto.h>
#include <libutil.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <poll.h>
#include <signal.h>
#include <termios.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#define MAXP 36000
#define FENETRE (1u << 20)
#define VERSION "SSH-2.0-POSIXNOYAU_1"

static int prise;
static unsigned char cle_hote[32], hote_publique[32];
static unsigned char cle_entree[64], cle_sortie[64], session[32];
static uint32_t seq_entree, seq_sortie;
static int chiffre_entree, chiffre_sortie;

/* un tampon qu'on remplit (o) ou qu'on lit (p, fin) */
struct ecrit { unsigned char o[MAXP + 1024]; size_t n; };
struct lu { const unsigned char *p, *fin; };

static void quitte(void) { _exit(1); }
static void pose(struct ecrit *e, const void *d, size_t n) { if (e->n + n > sizeof e->o) quitte(); memcpy(e->o + e->n, d, n); e->n += n; }
static void pose_octet(struct ecrit *e, int v) { unsigned char c = v; pose(e, &c, 1); }
static void be32(unsigned char *o, uint32_t v) { o[0] = v >> 24; o[1] = v >> 16; o[2] = v >> 8; o[3] = v; }
static uint32_t de32(const unsigned char *o) { return (uint32_t)o[0] << 24 | (uint32_t)o[1] << 16 | (uint32_t)o[2] << 8 | o[3]; }
static void pose_u32(struct ecrit *e, uint32_t v) { unsigned char o[4]; be32(o, v); pose(e, o, 4); }
static void pose_chaine(struct ecrit *e, const void *d, size_t n) { pose_u32(e, n); pose(e, d, n); }
static void pose_texte(struct ecrit *e, const char *s) { pose_chaine(e, s, strlen(s)); }

static int octet(struct lu *l) { if (l->p >= l->fin) quitte(); return *l->p++; }
static uint32_t lit_u32(struct lu *l) { if (l->fin - l->p < 4) quitte(); l->p += 4; return de32(l->p - 4); }
static const unsigned char *chaine(struct lu *l, size_t *n)
{
    *n = lit_u32(l);
    if (*n > (size_t)(l->fin - l->p)) quitte();
    l->p += *n;
    return l->p - *n;
}
static int vaut(const unsigned char *s, size_t n, const char *t) { return n == strlen(t) && !memcmp(s, t, n); }

static void lit_tout(void *d, size_t n)
{
    for (size_t f = 0; f < n; ) {
        ssize_t r = read(prise, (char *)d + f, n - f);
        if (r <= 0 && errno != EINTR) quitte();
        if (r > 0) f += r;
    }
}
static void ecrit_tout(int fd, const void *d, size_t n)
{
    for (size_t f = 0; f < n; ) {
        ssize_t r = write(fd, (const char *)d + f, n - f);
        if (r <= 0 && errno != EINTR && errno != EAGAIN) quitte();
        if (r > 0) f += r;
    }
}
/* le nonce de chacha20-poly1305@openssh.com est le numero du paquet */
static void nonce_de(unsigned char n[12], uint32_t seq) { memset(n, 0, 12); be32(n + 8, seq); }

static void envoie(const struct ecrit *charge)
{
    static unsigned char p[sizeof charge->o + 64];
    size_t corps = 1 + charge->n, bloc = 8;
    size_t bourre = bloc - ((chiffre_sortie ? corps : corps + 4) % bloc);
    if (bourre < 4) bourre += bloc;
    size_t longueur = corps + bourre, total = 4 + longueur;
    be32(p, longueur);
    p[4] = bourre;
    memcpy(p + 5, charge->o, charge->n);
    if (getentropy(p + 5 + charge->n, bourre)) quitte();
    if (chiffre_sortie) {
        unsigned char n[12], cle_mac[64];
        struct poly1305 m;
        nonce_de(n, seq_sortie);
        chacha20_xor(cle_sortie + 32, 0, n, p, 4);                /* la longueur, avec la seconde cle */
        chacha20_bloc(cle_sortie, 0, n, cle_mac);
        chacha20_xor(cle_sortie, 1, n, p + 4, longueur);
        poly1305_debut(&m, cle_mac); poly1305_ajoute(&m, p, total); poly1305_fin(&m, p + total);
        total += 16;
    }
    seq_sortie++;
    ecrit_tout(prise, p, total);
}

/* lit un paquet ; rend sa charge dans l */
static void recoit_brut(struct lu *l)
{
    static unsigned char p[MAXP + 64];
    unsigned char tete[4], n[12];
    lit_tout(p, 4);
    memcpy(tete, p, 4);
    if (chiffre_entree) { nonce_de(n, seq_entree); chacha20_xor(cle_entree + 32, 0, n, tete, 4); }
    uint32_t longueur = de32(tete);
    if (longueur < 5 || longueur > MAXP) quitte();
    lit_tout(p + 4, longueur + (chiffre_entree ? 16 : 0));
    if (chiffre_entree) {
        unsigned char cle_mac[64], etiquette[16];
        struct poly1305 m;
        chacha20_bloc(cle_entree, 0, n, cle_mac);
        poly1305_debut(&m, cle_mac); poly1305_ajoute(&m, p, 4 + longueur); poly1305_fin(&m, etiquette);
        if (compare_secret(etiquette, p + 4 + longueur, 16)) quitte();
        chacha20_xor(cle_entree, 1, n, p + 4, longueur);
    }
    seq_entree++;
    if (p[4] >= longueur - 1) quitte();
    l->p = p + 5;
    l->fin = p + 4 + longueur - p[4];
}
/* un paquet utile : on passe IGNORE, DEBUG, UNIMPLEMENTED et les demandes globales */
static int recoit(struct lu *l)
{
    for (;;) {
        recoit_brut(l);
        int t = octet(l);
        if (t == 1) _exit(0);                                     /* DISCONNECT */
        if (t == 2 || t == 3 || t == 4) continue;
        if (t == 80) {                                            /* GLOBAL_REQUEST */
            size_t n;
            chaine(l, &n);
            if (octet(l)) { struct ecrit e = { .n = 0 }; pose_octet(&e, 82); envoie(&e); }
            continue;
        }
        return t;
    }
}

/* ---------- echange de cles ---------- */
static void liste_kex(struct ecrit *e)
{
    static const char *const listes[] = { "curve25519-sha256,curve25519-sha256@libssh.org", "ssh-ed25519",
        "chacha20-poly1305@openssh.com", "chacha20-poly1305@openssh.com", "hmac-sha2-256", "hmac-sha2-256", "none", "none", "", "" };
    unsigned char alea[16];
    if (getentropy(alea, sizeof alea)) quitte();
    pose_octet(e, 20);
    pose(e, alea, sizeof alea);
    for (int i = 0; i < 10; i++) pose_texte(e, listes[i]);
    pose_octet(e, 0); pose_u32(e, 0);
}
static void condense_chaine(struct sha256 *h, const void *d, size_t n)
{
    unsigned char l[4];
    be32(l, n);
    sha256_ajoute(h, l, 4);
    sha256_ajoute(h, d, n);
}
static void derive(unsigned char cle[64], const unsigned char *k, size_t nk, const unsigned char h[32], char lettre)
{
    struct sha256 c;
    sha256_debut(&c); sha256_ajoute(&c, k, nk); sha256_ajoute(&c, h, 32); sha256_ajoute(&c, &lettre, 1); sha256_ajoute(&c, session, 32);
    sha256_fin(&c, cle);
    sha256_debut(&c); sha256_ajoute(&c, k, nk); sha256_ajoute(&c, h, 32); sha256_ajoute(&c, cle, 32);
    sha256_fin(&c, cle + 32);
}
static void echange_de_cles(const char *version_client)
{
    static struct ecrit mien, reponse;
    static unsigned char sien[MAXP];
    struct lu l;
    mien.n = 0;
    liste_kex(&mien);
    envoie(&mien);
    if (recoit(&l) != 20) quitte();
    size_t nsien = l.fin - (l.p - 1);
    memcpy(sien, l.p - 1, nsien);
    if (recoit(&l) != 30) quitte();                               /* KEX_ECDH_INIT */
    size_t n;
    const unsigned char *q = chaine(&l, &n);
    if (n != 32) quitte();
    unsigned char qc[32], secret[32], mon_point[32], partage[32], neuf[32] = { 9 };
    memcpy(qc, q, 32);
    if (getentropy(secret, 32)) quitte();
    x25519(mon_point, secret, neuf);
    x25519(partage, secret, qc);
    unsigned char zero[32] = { 0 };
    if (!compare_secret(partage, zero, 32)) quitte();

    static struct ecrit k, ks, sig;
    ks.n = sig.n = k.n = 0;
    pose_texte(&ks, "ssh-ed25519");
    pose_chaine(&ks, hote_publique, 32);
    int d = 0;                                                    /* le secret partage, ecrit comme un mpint */
    while (d < 31 && !partage[d]) d++;
    pose_u32(&k, 32 - d + (partage[d] >> 7));
    if (partage[d] >> 7) pose_octet(&k, 0);
    pose(&k, partage + d, 32 - d);

    struct sha256 c;
    unsigned char h[32], signature[64];
    sha256_debut(&c);
    condense_chaine(&c, version_client, strlen(version_client));
    condense_chaine(&c, VERSION, strlen(VERSION));
    condense_chaine(&c, sien, nsien);
    condense_chaine(&c, mien.o, mien.n);
    condense_chaine(&c, ks.o, ks.n);
    condense_chaine(&c, qc, 32);
    condense_chaine(&c, mon_point, 32);
    sha256_ajoute(&c, k.o, k.n);
    sha256_fin(&c, h);
    memcpy(session, h, 32);
    ed25519_signe(signature, h, 32, cle_hote);
    pose_texte(&sig, "ssh-ed25519");
    pose_chaine(&sig, signature, 64);

    reponse.n = 0;
    pose_octet(&reponse, 31);
    pose_chaine(&reponse, ks.o, ks.n);
    pose_chaine(&reponse, mon_point, 32);
    pose_chaine(&reponse, sig.o, sig.n);
    envoie(&reponse);
    reponse.n = 0;
    pose_octet(&reponse, 21);                                     /* NEWKEYS */
    envoie(&reponse);
    derive(cle_entree, k.o, k.n, h, 'C');
    derive(cle_sortie, k.o, k.n, h, 'D');
    chiffre_sortie = 1;
    if (recoit(&l) != 21) quitte();
    chiffre_entree = 1;
    efface_secret(secret, sizeof secret); efface_secret(partage, sizeof partage); efface_secret(k.o, k.n);
}

/* ---------- authentification ---------- */
static int base64(const char *s, unsigned char *o, int max)
{
    uint32_t v = 0;
    int bits = 0, n = 0;
    for (; *s && *s != ' ' && *s != '\n' && *s != '='; s++) {
        int c = *s >= 'A' && *s <= 'Z' ? *s - 'A' : *s >= 'a' && *s <= 'z' ? *s - 'a' + 26 : *s >= '0' && *s <= '9' ? *s - '0' + 52
              : *s == '+' ? 62 : *s == '/' ? 63 : -1;
        if (c < 0 || n >= max) return -1;
        v = v << 6 | c; bits += 6;
        if (bits >= 8) { bits -= 8; o[n++] = v >> bits; }
    }
    return n;
}
static int autorisee(const unsigned char *bloc, size_t n)
{
    FILE *f = fopen("/etc/ssh/authorized_keys", "r");
    if (!f) return 0;
    char ligne[512];
    int oui = 0;
    while (!oui && fgets(ligne, sizeof ligne, f)) {
        unsigned char b[128];
        if (strncmp(ligne, "ssh-ed25519 ", 12)) continue;
        int m = base64(ligne + 12, b, sizeof b);
        oui = m > 0 && (size_t)m == n && !memcmp(b, bloc, n);
    }
    fclose(f);
    return oui;
}
static void authentifie(void)
{
    struct lu l;
    static struct ecrit e, signe;
    size_t n;
    if (recoit(&l) != 5) quitte();
    const unsigned char *s = chaine(&l, &n);
    if (!vaut(s, n, "ssh-userauth")) quitte();
    e.n = 0; pose_octet(&e, 6); pose_texte(&e, "ssh-userauth"); envoie(&e);
    for (int essai = 0; essai < 20; essai++) {
        if (recoit(&l) != 50) quitte();
        size_t nu, ns, nm, na, nb, ng;
        const unsigned char *u = chaine(&l, &nu), *service = chaine(&l, &ns), *methode = chaine(&l, &nm);
        if (vaut(methode, nm, "publickey") && vaut(u, nu, "root") && vaut(service, ns, "ssh-connection")) {
            int signee = octet(&l);
            const unsigned char *alg = chaine(&l, &na), *bloc = chaine(&l, &nb);
            if (vaut(alg, na, "ssh-ed25519") && autorisee(bloc, nb)) {
                if (!signee) {                                    /* PK_OK : cette cle conviendrait */
                    e.n = 0; pose_octet(&e, 60); pose_chaine(&e, alg, na); pose_chaine(&e, bloc, nb); envoie(&e);
                    continue;
                }
                const unsigned char *g = chaine(&l, &ng);
                struct lu b = { bloc, bloc + nb }, sg = { g, g + ng };
                size_t x, np, nsig;
                chaine(&b, &x);
                const unsigned char *pk = chaine(&b, &np);
                chaine(&sg, &x);
                const unsigned char *sig = chaine(&sg, &nsig);
                signe.n = 0;
                pose_chaine(&signe, session, 32); pose_octet(&signe, 50);
                pose_chaine(&signe, u, nu); pose_chaine(&signe, service, ns); pose_texte(&signe, "publickey");
                pose_octet(&signe, 1); pose_chaine(&signe, alg, na); pose_chaine(&signe, bloc, nb);
                if (np == 32 && nsig == 64 && !ed25519_verifie(sig, signe.o, signe.n, pk)) {
                    e.n = 0; pose_octet(&e, 52); envoie(&e);
                    return;
                }
            }
        }
        e.n = 0; pose_octet(&e, 51); pose_texte(&e, "publickey"); pose_octet(&e, 0); envoie(&e);
    }
    quitte();
}

/* ---------- la session ---------- */
static uint32_t lui, fenetre_lui, paquet_lui;
static pid_t fils;
static int vers_fils = -1, du_fils = -1, err_fils = -1, avec_pty;
static struct winsize taille = { 25, 80, 0, 0 };

static void message(int type)                   /* un message qui ne porte que le numero du canal */
{
    static struct ecrit e;
    e.n = 0; pose_octet(&e, type); pose_u32(&e, lui); envoie(&e);
}
static int lance(const char *commande)
{
    char *shell[] = { "sh", NULL }, *avec[] = { "sh", "-c", (char *)commande, NULL };
    char **arg = commande ? avec : shell;
    int e[2], s[2], r[2];
    if (avec_pty) {
        int maitre;
        fils = forkpty(&maitre, NULL, NULL, &taille);
        if (fils < 0) return -1;
        if (fils) { vers_fils = du_fils = maitre; return 0; }
    } else {
        if (pipe(e) || pipe(s) || pipe(r)) return -1;
        fils = fork();
        if (fils < 0) return -1;
        if (fils) { close(e[0]); close(s[1]); close(r[1]); vers_fils = e[1]; du_fils = s[0]; err_fils = r[0]; return 0; }
        setsid();
        dup2(e[0], 0); dup2(s[1], 1); dup2(r[1], 2);
        close(e[0]); close(e[1]); close(s[0]); close(s[1]); close(r[0]); close(r[1]);
    }
    close(prise);
    signal(SIGPIPE, SIG_DFL); signal(SIGCHLD, SIG_DFL);
    setenv("HOME", "/root", 1); setenv("PATH", "/bin", 1); setenv("PS1", "OSPX# ", 1);
    if (avec_pty) setenv("TERM", "vt100", 1);
    if (chdir("/root")) chdir("/");
    execv("/bin/sh", arg);
    _exit(127);
}
static void ferme_vers(void)
{
    if (vers_fils >= 0 && vers_fils != du_fils) close(vers_fils);
    vers_fils = -1;
}
static void donnees(int type, const unsigned char *d, size_t n)
{
    static struct ecrit e;
    e.n = 0;
    pose_octet(&e, type ? 95 : 94); pose_u32(&e, lui);
    if (type) pose_u32(&e, type);
    pose_chaine(&e, d, n);
    envoie(&e);
    fenetre_lui -= n;
}
static void lit_sortie(int *fd, int type)
{
    static unsigned char t[16384];
    size_t max = sizeof t;
    if (max > fenetre_lui) max = fenetre_lui;
    if (max > paquet_lui) max = paquet_lui;
    if (!max) return;
    ssize_t r = read(*fd, t, max);
    if (r > 0) donnees(type, t, r);
    else if (r == 0 || (errno != EINTR && errno != EAGAIN)) { close(*fd); if (vers_fils == *fd) vers_fils = -1; *fd = -1; }
}
static void traite_message(void)
{
    struct lu l;
    static struct ecrit e;
    size_t n;
    int t = recoit(&l);
    if (t == 97) { if (fils > 0) kill(-fils, SIGHUP); _exit(0); }       /* CHANNEL_CLOSE */
    if (t == 98) {                                                      /* CHANNEL_REQUEST */
        lit_u32(&l);
        const unsigned char *quoi = chaine(&l, &n);
        int repondre = octet(&l), bon = 0;
        if (vaut(quoi, n, "pty-req") && !fils) {
            size_t x;
            chaine(&l, &x);
            taille.ws_col = lit_u32(&l); taille.ws_row = lit_u32(&l);
            avec_pty = bon = 1;
        } else if (vaut(quoi, n, "shell") && !fils) {
            bon = !lance(NULL);
        } else if (vaut(quoi, n, "exec") && !fils) {
            size_t x;
            const unsigned char *c = chaine(&l, &x);
            char *commande = strndup((const char *)c, x);
            bon = commande && !lance(commande);
            free(commande);
        } else if (vaut(quoi, n, "window-change") && avec_pty && du_fils >= 0) {
            taille.ws_col = lit_u32(&l); taille.ws_row = lit_u32(&l);
            bon = !ioctl(du_fils, TIOCSWINSZ, &taille);
        }
        if (repondre) message(bon ? 99 : 100);
    } else if (t == 94) {                                               /* CHANNEL_DATA */
        lit_u32(&l);
        const unsigned char *d = chaine(&l, &n);
        if (vers_fils >= 0 && write(vers_fils, d, n) < 0) ferme_vers();
        e.n = 0; pose_octet(&e, 93); pose_u32(&e, lui); pose_u32(&e, n); envoie(&e);
    } else if (t == 93) {                                               /* WINDOW_ADJUST */
        lit_u32(&l);
        fenetre_lui += lit_u32(&l);
    } else if (t == 96) {                                               /* EOF : fin de l'entree */
        if (avec_pty) { if (vers_fils >= 0) write(vers_fils, "\4", 1); }
        else ferme_vers();
    } else if (t == 20) quitte();                                       /* nouvel echange de cles : non gere */
}
static void session_ssh(void)
{
    struct lu l;
    static struct ecrit e;
    size_t n;
    if (recoit(&l) != 90) quitte();                                     /* CHANNEL_OPEN */
    const unsigned char *genre = chaine(&l, &n);
    if (!vaut(genre, n, "session")) quitte();
    lui = lit_u32(&l); fenetre_lui = lit_u32(&l); paquet_lui = lit_u32(&l);
    e.n = 0; pose_octet(&e, 91); pose_u32(&e, lui); pose_u32(&e, 0); pose_u32(&e, FENETRE); pose_u32(&e, 32768); envoie(&e);
    signal(SIGPIPE, SIG_IGN);
    for (;;) {
        struct pollfd p[3] = { { prise, POLLIN, 0 }, { fenetre_lui ? du_fils : -1, POLLIN, 0 }, { fenetre_lui ? err_fils : -1, POLLIN, 0 } };
        if (poll(p, 3, 1000) < 0) continue;
        if (p[1].revents) lit_sortie(&du_fils, 0);
        if (p[2].revents) lit_sortie(&err_fils, 1);
        if (p[0].revents) traite_message();
        if (fils > 0 && du_fils < 0 && err_fils < 0) break;
    }
    int etat = 0;
    waitpid(fils, &etat, 0);
    e.n = 0; pose_octet(&e, 98); pose_u32(&e, lui); pose_texte(&e, "exit-status"); pose_octet(&e, 0);
    pose_u32(&e, WIFEXITED(etat) ? WEXITSTATUS(etat) : 128 + WTERMSIG(etat));
    envoie(&e);
    message(96);
    message(97);
    alarm(10);
    for (;;) if (recoit(&l) == 97) _exit(0);
}
static void connexion(void)
{
    char version[256];
    size_t n = 0;
    alarm(60);                                          /* le temps de s'identifier */
    ecrit_tout(prise, VERSION "\r\n", strlen(VERSION) + 2);
    for (;;) {                                          /* la version du client, octet par octet */
        char c;
        lit_tout(&c, 1);
        if (c == '\n') break;
        if (c != '\r') { if (n >= sizeof version - 1) quitte(); version[n++] = c; }
    }
    version[n] = 0;
    if (strncmp(version, "SSH-2.0-", 8)) quitte();
    echange_de_cles(version);
    authentifie();
    alarm(0);
    session_ssh();
}

int main(int argc, char **argv)
{
    int port = 22, c;
    while ((c = getopt(argc, argv, "p:")) != -1) {
        if (c != 'p' || (port = atoi(optarg)) <= 0 || port > 65535) { fprintf(stderr, "usage : sshd [-p port]\n"); return 2; }
    }
    if (access("/etc/ssh/authorized_keys", R_OK)) { fprintf(stderr, "sshd : pas de /etc/ssh/authorized_keys, rien a faire\n"); return 1; }
    int f = open("/etc/ssh/cle_hote", O_RDONLY);
    if (f < 0 || read(f, cle_hote, 32) != 32) { if (getentropy(cle_hote, 32)) return 1; }
    else fchmod(f, 0600);
    if (f >= 0) close(f);
    ed25519_publique(hote_publique, cle_hote);

    int ecoute = socket(AF_INET, SOCK_STREAM, 0), un = 1;
    struct sockaddr_in a = { 0 };
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    setsockopt(ecoute, SOL_SOCKET, SO_REUSEADDR, &un, sizeof un);
    if (ecoute < 0 || bind(ecoute, (struct sockaddr *)&a, sizeof a) || listen(ecoute, 4)) { perror("sshd"); return 1; }
    pid_t p = fork();
    if (p) return p < 0;
    setsid();
    int vide = open("/dev/null", O_RDWR);
    if (vide >= 0) { dup2(vide, 0); dup2(vide, 1); dup2(vide, 2); if (vide > 2) close(vide); }
    for (;;) {
        while (waitpid(-1, NULL, WNOHANG) > 0) { }
        prise = accept(ecoute, NULL, NULL);
        if (prise < 0) { sleep(1); continue; }
        p = fork();
        if (!p) { close(ecoute); connexion(); _exit(0); }
        close(prise);
    }
}
