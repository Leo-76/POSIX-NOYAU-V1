/* essais : droits (set-uid, set-gid), groupes supplementaires, getty sur un pseudo-terminal, serveur de noms,
   interfaces et diffusion. A lancer par root, sur une machine dont la pile IP est eteinte. */
#include <libc.h>
#include <poll.h>
#include <utmpx.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>
#include <netdb.h>
#include <net/if.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <reseau_dev.h>

static int total, echecs;
#define V(c) do { total++; if (!(c)) { echecs++; printf("ECHEC ligne %d : %s (errno %d)\n", __LINE__, #c, errno); } } while (0)

static int dans_un_fils(int (*f)(void))
{
    int st;
    pid_t p = fork();
    if (!p) _exit(f());
    return p > 0 && waitpid(p, &st, 0) == p && WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}
static int ordinaire(void) { gid_t g = 1000; return setgroups(1, &g) || setgid(1000) || setuid(1000); }
static unsigned mode_de(const char *c) { struct stat s; return stat(c, &s) ? 0 : s.st_mode & 07777; }
static void cree(const char *c, int mode) { unlink(c); int f = open(c, O_CREAT | O_WRONLY, 0600); write(f, "abc", 3); fchmod(f, mode); close(f); }

static int ecrit_autre(void)
{
    if (ordinaire()) return 1;
    int f = open("/tmp/essai_sys/ecrit", O_WRONLY);
    if (f < 0 || write(f, "x", 1) != 1) return 2;
    if (truncate("/tmp/essai_sys/coupe", 1)) return 3;
    f = open("/tmp/essai_sys/vide", O_WRONLY | O_TRUNC);
    if (f < 0) return 4;
    f = open("/tmp/essai_sys/fcoupe", O_WRONLY);
    if (f < 0 || ftruncate(f, 0)) return 5;
    return 0;
}
/* projections partagees : la premiere ecriture d'un non-root retire les bits set-uid et set-gid */
static int ecrit_projete(void)
{
    if (ordinaire()) return 1;
    int f = open("/tmp/essai_sys/proj", O_RDWR), g = open("/tmp/essai_sys/prot", O_RDWR);
    char *a = mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, f, 0);
    char *b = mmap(0, 4096, PROT_READ, MAP_SHARED, g, 0);
    if (a == MAP_FAILED || b == MAP_FAILED || a[0] != 'a') return 2;
    if (mode_de("/tmp/essai_sys/proj") != 06777) return 3;          /* projeter sans ecrire ne change rien */
    a[0] = 'z';
    if (mode_de("/tmp/essai_sys/proj") != 0777 || a[0] != 'z') return 4;
    if (mprotect(b, 4096, PROT_READ | PROT_WRITE)) return 5;
    if (mode_de("/tmp/essai_sys/prot") != 06777) return 6;
    int z = open("/dev/zero", O_RDONLY);                             /* ecriture faite par le noyau */
    if (read(z, b, 1) != 1 || mode_de("/tmp/essai_sys/prot") != 0777) return 7;
    cree("/tmp/essai_sys/apres", 0600);                              /* bits poses apres la projection */
    int h = open("/tmp/essai_sys/apres", O_RDWR);
    char *c = mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, h, 0);
    c[0] = '1';
    if (chmod("/tmp/essai_sys/apres", 04700)) return 8;
    c[0] = '2';
    return mode_de("/tmp/essai_sys/apres") == 0700 ? 0 : 9;
}
static int root_projete(void)
{
    int f = open("/tmp/essai_sys/projroot", O_RDWR);
    char *a = mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, f, 0);
    a[0] = 'r';
    if (mode_de("/tmp/essai_sys/projroot") != 04777) return 1;       /* root garde les bits */
    if (ordinaire()) return 2;
    a[1] = 'o';
    return mode_de("/tmp/essai_sys/projroot") == 0777 ? 0 : 3;       /* mais plus apres les avoir quittes */
}
static int change_mode(void)
{
    if (ordinaire()) return 1;
    cree("/tmp/essai_sys/a_moi", 0600);
    if (chmod("/tmp/essai_sys/a_moi", 02750) || mode_de("/tmp/essai_sys/a_moi") != 02750) return 2;      /* de son groupe */
    if (chmod("/tmp/essai_sys/etranger", 02750) || mode_de("/tmp/essai_sys/etranger") != 0750) return 3; /* d'un autre groupe */
    int f = open("/tmp/essai_sys/etranger", O_RDONLY);
    if (f < 0 || fchmod(f, 02700) || mode_de("/tmp/essai_sys/etranger") != 0700) return 4;
    return 0;
}
static int groupes_poses(void)
{
    gid_t g[NGROUPS_MAX];
    if (initgroups("invite", 1000)) return 1;
    int n = getgroups(NGROUPS_MAX, g), a = 0, b = 0;
    for (int i = 0; i < n; i++) a |= g[i] == 1000, b |= g[i] == 100;
    return n == 2 && a && b ? 0 : 2;
}
static void droits(void)
{
    mkdir("/tmp/essai_sys", 0755); chmod("/tmp/essai_sys", 01777);
    static const char *noms[] = { "/tmp/essai_sys/ecrit", "/tmp/essai_sys/coupe", "/tmp/essai_sys/vide", "/tmp/essai_sys/fcoupe" };
    for (int i = 0; i < 4; i++) cree(noms[i], 06777);
    V(dans_un_fils(ecrit_autre) == 0);
    for (int i = 0; i < 4; i++) V(mode_de(noms[i]) == 0777);
    cree("/tmp/essai_sys/proj", 06777); cree("/tmp/essai_sys/prot", 06777); cree("/tmp/essai_sys/projroot", 04777);
    V(dans_un_fils(ecrit_projete) == 0);
    V(dans_un_fils(root_projete) == 0);
    cree("/tmp/essai_sys/root", 04755);
    int f = open("/tmp/essai_sys/root", O_WRONLY);
    V(write(f, "y", 1) == 1 && mode_de("/tmp/essai_sys/root") == 04755);
    close(f);
    cree("/tmp/essai_sys/etranger", 0600); V(!chown("/tmp/essai_sys/etranger", 1000, 100));
    V(dans_un_fils(change_mode) == 0);
    struct stat s;
    V(!mkdir("/tmp/essai_sys/equipe", 0775) && !chown("/tmp/essai_sys/equipe", 0, 100) && !chmod("/tmp/essai_sys/equipe", 02775));
    V(!mkdir("/tmp/essai_sys/equipe/sous", 0755) && !stat("/tmp/essai_sys/equipe/sous", &s) && s.st_gid == 100 && (s.st_mode & S_ISGID));
    cree("/tmp/essai_sys/equipe/f", 0644);
    V(!stat("/tmp/essai_sys/equipe/f", &s) && s.st_gid == 100 && !(s.st_mode & S_ISGID));
}
static int nom_de_connexion(void)
{
    char t[LOGIN_NAME_MAX];
    setenv("LOGNAME", "personne", 1);
    if (!getlogin() || strcmp(getlogin(), "root")) return 1;          /* la variable ne compte pas */
    if (getlogin_r(t, 2) != ERANGE) return 2;
    if (setlogin("invite") || getlogin_r(t, sizeof t) || strcmp(t, "invite")) return 3;
    if (setlogin("un-nom-bien-trop-long-pour-le-noyau-ici") != -1 || errno != EINVAL) return 4;
    if (ordinaire()) return 5;
    if (setlogin("root") != -1 || errno != EPERM) return 6;
    return getlogin() && !strcmp(getlogin(), "invite") ? 0 : 7;
}
static void groupes(void)
{
    gid_t g[8];
    int n = 8;
    V(getgrouplist("invite", 1000, g, &n) == 2 && n == 2 && g[0] == 1000 && g[1] == 100);
    n = 1;
    V(getgrouplist("invite", 1000, g, &n) == -1 && n == 2 && g[0] == 1000);
    V(dans_un_fils(groupes_poses) == 0);
    V(dans_un_fils(nom_de_connexion) == 0);
    V(getlogin() && !strcmp(getlogin(), "root"));    /* le fils n'a rien change ici */
}

/* lit sur m jusqu'a voir le texte attendu */
static int attend(int m, const char *voulu)
{
    static char t[1024];
    size_t n = 0;
    struct pollfd p = { m, POLLIN, 0 };
    while (n + 1 < sizeof t && poll(&p, 1, 8000) > 0) {
        ssize_t k = read(m, t + n, sizeof t - 1 - n);
        if (k <= 0) break;
        n += k; t[n] = 0;
        if (strstr(t, voulu)) return 1;
    }
    return 0;
}
static void getty(void)
{
    int m = posix_openpt(O_RDWR | O_NOCTTY);
    V(m >= 0 && !grantpt(m) && !unlockpt(m));
    char *nom = ptsname(m);
    pid_t p = fork();
    if (!p) { close(m); execl("/usr/libexec/getty", "getty", nom, (char *)0); _exit(127); }
    V(attend(m, "login : "));
    V(write(m, "\n", 1) == 1 && attend(m, "login : "));          /* nom vide : redemande */
    V(write(m, "invite\n", 7) == 7 && attend(m, "Mot de passe : "));
    V(write(m, "rien\n", 5) == 5 && attend(m, "login: refuse"));  /* compte verrouille */
    int st;
    V(waitpid(p, &st, 0) == p && WIFEXITED(st) && WEXITSTATUS(st) == 1);
    close(m);
}

/* ce que le maitre recoit quand l'esclave ecrit "a\r\nb" avec ces reglages de sortie */
static int sortie(unsigned oflag, const char *voulu)
{
    int m = posix_openpt(O_RDWR | O_NOCTTY);
    if (m < 0 || grantpt(m) || unlockpt(m)) return 0;
    int e = open(ptsname(m), O_RDWR | O_NOCTTY);
    struct termios t;
    char r[32];
    int bon = e >= 0 && !tcgetattr(e, &t);
    t.c_oflag = oflag;
    bon = bon && !tcsetattr(e, TCSANOW, &t) && write(e, "a\r\nb", 4) == 4;
    ssize_t n = bon ? read(m, r, sizeof r) : 0;
    close(e); close(m);
    return n == (ssize_t)strlen(voulu) && !memcmp(r, voulu, n);
}
static void terminaux(void)
{
    V(ttyname(0) && !strcmp(ttyname(0), "/dev/console"));
    V(sortie(OPOST | ONLCR, "a\r\r\nb"));
    V(sortie(OPOST, "a\r\nb"));
    V(sortie(OPOST | OCRNL, "a\n\nb"));
    V(sortie(OPOST | OCRNL | ONLCR, "a\n\r\nb"));
    V(sortie(OPOST | ONLRET, "a\r\nb"));
    V(sortie(ONLCR | OCRNL, "a\r\nb"));                /* sans OPOST : rien n'est change */
}
static int ecrit_ttys(const char *texte)
{
    int f = open("/etc/ttys", O_WRONLY | O_TRUNC);
    int bon = f >= 0 && write(f, texte, strlen(texte)) == (ssize_t)strlen(texte);
    close(f);
    return bon && !kill(1, SIGHUP);
}
static void init_lance_getty(void)
{
    struct utmpx *u;
    int demarrage = 0;
    setutxent();
    while ((u = getutxent())) if (u->ut_type == BOOT_TIME && u->ut_tv.tv_sec > 0) demarrage++;
    endutxent();
    V(demarrage == 1);

    char avant[1024];
    int f = open("/etc/ttys", O_RDONLY);
    ssize_t n = read(f, avant, sizeof avant - 1);
    close(f);
    V(n > 0);
    avant[n > 0 ? n : 0] = 0;
    int m = posix_openpt(O_RDWR | O_NOCTTY);
    V(m >= 0 && !grantpt(m) && !unlockpt(m) && !strcmp(ptsname(m), "/dev/pts/0"));
    V(ecrit_ttys("pts/0 getty\n") && attend(m, "login : "));
    V(write(m, "invite\n", 7) == 7 && attend(m, "Mot de passe : "));
    sleep(3);                                            /* au-dela de ce qu'init tient pour un arret rapide */
    V(write(m, "rien\n", 5) == 5 && attend(m, "login: refuse"));
    sleep(2);                                             /* entre deux getty, l'esclave est ferme */
    V(attend(m, "login : "));                            /* init relance getty */
    V(ecrit_ttys(avant));                                /* et l'arrete quand la ligne est retiree */
    sleep(1);
    struct pollfd p = { m, POLLIN, 0 };
    char t[256];
    while (poll(&p, 1, 0) > 0 && read(m, t, sizeof t) > 0) { }
    write(m, "\n", 1);
    V(!attend(m, "login : "));
    close(m);
}
/* ---------- un petit serveur de noms sur la boucle locale ---------- */
static int question(const unsigned char *q, const char *nom)
{
    char t[256];
    int p = 12, k = 0;
    while (q[p]) { memcpy(t + k, q + p + 1, q[p]); k += q[p]; p += q[p] + 1; t[k++] = '.'; }
    t[k ? k - 1 : 0] = 0;
    return !strcmp(t, nom);
}
static void serveur(int s)
{
    for (;;) {
        unsigned char m[512];
        struct sockaddr_in de;
        socklen_t l = sizeof de;
        int n = recvfrom(s, m, sizeof m - 100, 0, (struct sockaddr *)&de, &l);
        if (n < 17) continue;
        int type = m[n - 3];
        m[2] = 0x81; m[3] = 0x80;
        static const unsigned char a[] = { 0xc0, 12, 0, 5, 0, 1, 0, 0, 0, 60, 0, 2, 0xc0, 12,      /* un CNAME a sauter */
            0xc0, 12, 0, 1, 0, 1, 0, 0, 0, 60, 0, 4, 10, 1, 2, 3, 0xc0, 12, 0, 1, 0, 1, 0, 0, 0, 60, 0, 4, 10, 1, 2, 4 };
        static const unsigned char ptr[] = { 0xc0, 12, 0, 12, 0, 1, 0, 0, 0, 60, 0, 15, 7, 'm', 'a', 'c', 'h', 'i', 'n', 'e', 5, 'e', 's', 's', 'a', 'i', 0 };
        if (type == 1 && question(m, "machine.essai")) { m[7] = 3; memcpy(m + n, a, sizeof a); n += sizeof a; }
        else if (type == 12 && question(m, "3.2.1.10.in-addr.arpa")) { m[7] = 1; memcpy(m + n, ptr, sizeof ptr); n += sizeof ptr; }
        else if (type == 12 && question(m, "9.9.9.10.in-addr.arpa")) {      /* nom qui renvoie a lui-meme */
            unsigned char boucle[] = { 0xc0, 12, 0, 12, 0, 1, 0, 0, 0, 60, 0, 2, 0xc0, 0 };
            boucle[13] = n + 12;
            m[7] = 1; memcpy(m + n, boucle, sizeof boucle); n += sizeof boucle;
        } else if (question(m, "coupe.essai")) { m[7] = 1; memcpy(m + n, a + 14, 8); n += 8; }     /* reponse tronquee */
        else if (type == 1 && question(m, "gros.essai")) m[2] |= 2;          /* tronquee : redemander en TCP */
        else m[3] = 0x83;
        sendto(s, m, n, 0, (struct sockaddr *)&de, l);
    }
}
static void serveur_tcp(int s)
{
    for (;;) {
        unsigned char m[600];
        int c = accept(s, NULL, NULL);
        if (c < 0) continue;
        int n = recv(c, m, 500, 0);
        if (n >= 19 && question(m + 2, "gros.essai")) {
            static const unsigned char a[] = { 0xc0, 12, 0, 1, 0, 1, 0, 0, 0, 60, 0, 4, 10, 7, 7, 7 };
            m[4] = 0x81; m[5] = 0x80; m[9] = 1;                  /* apres les deux octets de longueur */
            memcpy(m + n, a, sizeof a); n += sizeof a;
            m[0] = (n - 2) >> 8; m[1] = n - 2;
            send(c, m, n, 0);
        }
        close(c);
    }
}
static int adresses(const char *nom, char *t)
{
    struct addrinfo v = { 0 }, *l, *p;
    v.ai_family = AF_INET; v.ai_socktype = SOCK_STREAM;
    int r = getaddrinfo(nom, NULL, &v, &l);
    *t = 0;
    if (r) return r;
    for (p = l; p; p = p->ai_next) strcat(t, inet_ntoa(((struct sockaddr_in *)p->ai_addr)->sin_addr)), strcat(t, " ");
    freeaddrinfo(l);
    return 0;
}
static int inverse(const char *ip, char *nom, size_t n, int fl)
{
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    inet_pton(AF_INET, ip, &a.sin_addr);
    return getnameinfo((struct sockaddr *)&a, sizeof a, nom, n, NULL, 0, fl);
}
static void resolution(const char *texte)
{
    int f = open("/etc/resolv.conf", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    write(f, texte, strlen(texte));
    close(f);
}
static void noms(void)
{
    static char ancien[512];
    int f = open("/etc/resolv.conf", O_RDONLY);
    ssize_t n = read(f, ancien, sizeof ancien - 1);
    ancien[n > 0 ? n : 0] = 0;
    close(f);
    char t[256];
    V(adresses("machine.essai", t) == EAI_NONAME);                /* aucun serveur par defaut */
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET; a.sin_port = htons(53); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    V(!bind(s, (struct sockaddr *)&a, sizeof a));
    pid_t p = fork();
    if (!p) serveur(s);
    close(s);
    int e = socket(AF_INET, SOCK_STREAM, 0);
    V(!bind(e, (struct sockaddr *)&a, sizeof a) && !listen(e, 4));
    pid_t pt = fork();
    if (!pt) serveur_tcp(e);
    close(e);
    resolution("# essai\nnameserver 127.0.0.1\n");
    V(!adresses("machine.essai", t) && !strcmp(t, "10.1.2.3 10.1.2.4 "));
    V(!adresses("localhost", t) && !strcmp(t, "127.0.0.1 "));      /* /etc/hosts passe d'abord */
    V(adresses("absent.essai", t) == EAI_NONAME);
    V(adresses("coupe.essai", t) == EAI_NONAME);
    V(adresses("a..b", t) == EAI_NONAME);
    V(!inverse("10.1.2.3", t, sizeof t, 0) && !strcmp(t, "machine.essai"));
    V(!inverse("10.1.2.3", t, sizeof t, NI_NOFQDN) && !strcmp(t, "machine"));
    V(!inverse("10.1.2.3", t, sizeof t, NI_NUMERICHOST) && !strcmp(t, "10.1.2.3"));
    V(!inverse("10.9.9.9", t, sizeof t, 0) && !strcmp(t, "10.9.9.9"));
    V(inverse("10.8.8.8", t, sizeof t, NI_NAMEREQD) == EAI_NONAME);
    V(!adresses("gros.essai", t) && !strcmp(t, "10.7.7.7 "));     /* reponse tronquee, puis TCP */
    resolution("nameserver 127.0.0.2\nnameserver 127.0.0.1\noptions timeout:1 attempts:1\n");
    V(!adresses("machine.essai", t) && !strcmp(t, "10.1.2.3 10.1.2.4 "));     /* le premier serveur se tait */
    resolution("nameserver 127.0.0.1\nsearch ailleurs essai\n");
    struct addrinfo v = { 0 }, *l = NULL;
    v.ai_family = AF_INET; v.ai_flags = AI_CANONNAME;
    V(!getaddrinfo("machine", NULL, &v, &l) && !strcmp(l->ai_canonname, "machine.essai"));
    if (l) freeaddrinfo(l);
    V(adresses("machine.", t) == EAI_NONAME);                     /* nom absolu : pas de recherche */
    kill(p, SIGKILL);
    kill(pt, SIGKILL);
    waitpid(p, NULL, 0);
    waitpid(pt, NULL, 0);
    V(!adresses("machine", t) && !strcmp(t, "10.1.2.3 10.1.2.4 "));            /* le cache, serveurs arretes */
    resolution("nameserver 127.0.0.1\noptions timeout:1 attempts:1\n");
    V(adresses("autre.essai", t) == EAI_AGAIN);                   /* une panne n'est pas une absence */
    resolution(ancien);
}

/* la boucle locale IPv6 : un flot, des datagrammes, les noms */
static void ipv6(void)
{
    struct sockaddr_in6 a = { 0 }, de;
    socklen_t l = sizeof a;
    char b[INET6_ADDRSTRLEN], service[16];
    a.sin6_family = AF_INET6; a.sin6_addr = in6addr_loopback;
    int e = socket(AF_INET6, SOCK_STREAM, 0), oui = 1, non = 0;
    V(e >= 0 && !bind(e, (struct sockaddr *)&a, sizeof a) && !listen(e, 2));
    V(!setsockopt(e, IPPROTO_IPV6, IPV6_V6ONLY, &oui, sizeof oui) && setsockopt(e, IPPROTO_IPV6, IPV6_V6ONLY, &non, sizeof non) == -1);
    V(!getsockname(e, (struct sockaddr *)&a, &l) && l == sizeof a && a.sin6_family == AF_INET6 && a.sin6_port);
    pid_t p = fork();
    if (!p) {
        int c = socket(AF_INET6, SOCK_STREAM, 0);
        _exit(connect(c, (struct sockaddr *)&a, sizeof a) || write(c, "six", 3) != 3);
    }
    l = sizeof de;
    int c = accept(e, (struct sockaddr *)&de, &l);
    char t[8] = "";
    V(c >= 0 && l == sizeof de && de.sin6_family == AF_INET6 && IN6_IS_ADDR_LOOPBACK(&de.sin6_addr));
    V(read(c, t, sizeof t) == 3 && !memcmp(t, "six", 3));
    int st;
    V(waitpid(p, &st, 0) == p && WIFEXITED(st) && !WEXITSTATUS(st));
    close(c);
    /* les ports des deux familles sont a part */
    struct sockaddr_in q = { 0 };
    q.sin_family = AF_INET; q.sin_port = a.sin6_port; q.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int c4 = socket(AF_INET, SOCK_STREAM, 0);
    V(connect(c4, (struct sockaddr *)&q, sizeof q) == -1 && errno == ECONNREFUSED);
    close(c4); close(e);
    int u = socket(AF_INET6, SOCK_DGRAM, 0), v = socket(AF_INET6, SOCK_DGRAM, 0);
    a.sin6_port = htons(5353);
    V(!bind(u, (struct sockaddr *)&a, sizeof a) && sendto(v, "udp", 3, 0, (struct sockaddr *)&a, sizeof a) == 3);
    l = sizeof de;
    V(recvfrom(u, t, sizeof t, 0, (struct sockaddr *)&de, &l) == 3 && l == sizeof de && IN6_IS_ADDR_LOOPBACK(&de.sin6_addr));
    V(sendto(u, "ok", 2, 0, (struct sockaddr *)&de, l) == 2 && recv(v, t, sizeof t, 0) == 2);
    close(u); close(v);
    int d = socket(AF_INET6, SOCK_DGRAM, 0);
    inet_pton(AF_INET6, "2001:db8::1", &a.sin6_addr);
    V(bind(d, (struct sockaddr *)&a, sizeof a) == -1 && errno == EADDRNOTAVAIL);
    V(sendto(d, "x", 1, 0, (struct sockaddr *)&a, sizeof a) == -1 && errno == ENETUNREACH);
    close(d);

    V(inet_pton(AF_INET6, "::1", &a.sin6_addr) == 1 && !strcmp(inet_ntop(AF_INET6, &a.sin6_addr, b, sizeof b), "::1"));
    struct addrinfo w = { 0 }, *r = NULL;
    w.ai_family = AF_INET6; w.ai_socktype = SOCK_STREAM;
    V(!getaddrinfo("localhost", "80", &w, &r) && r->ai_family == AF_INET6 && !r->ai_next
        && IN6_IS_ADDR_LOOPBACK(&((struct sockaddr_in6 *)r->ai_addr)->sin6_addr));
    V(!getnameinfo(r->ai_addr, r->ai_addrlen, b, sizeof b, service, sizeof service, NI_NUMERICHOST | NI_NUMERICSERV)
        && !strcmp(b, "::1") && !strcmp(service, "80"));
    V(!getnameinfo(r->ai_addr, r->ai_addrlen, b, sizeof b, NULL, 0, 0) && !strcmp(b, "localhost"));
    freeaddrinfo(r);
    w.ai_family = AF_UNSPEC;
    V(!getaddrinfo(NULL, "80", &w, &r) && r->ai_family == AF_INET && r->ai_next && r->ai_next->ai_family == AF_INET6);
    freeaddrinfo(r);
    V(getaddrinfo("127.0.0.1", NULL, &(struct addrinfo){ .ai_family = AF_INET6 }, &r) == EAI_NONAME);
}
static int lit_config(void)
{
    if (ordinaire()) return 1;
    struct reseau_ip c;
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (syscall(SYS_ioctl, s, RESEAU_LIT_IP, (long)&c)) return 2;
    return syscall(SYS_ioctl, s, RESEAU_POSE_IP, (long)&c) == -1 && errno == ENOTTY ? 0 : 3;
}
static void interfaces(void)
{
    char b[IF_NAMESIZE];
    V(dans_un_fils(lit_config) == 0);
    int d = open("/dev/reseau", O_RDONLY);
    struct reseau_ip c = { 0 };
    inet_pton(AF_INET, "10.0.2.15", &c.adresse);
    inet_pton(AF_INET, "255.255.255.0", &c.masque);
    V(d >= 0 && !syscall(SYS_ioctl, d, RESEAU_POSE_IP, (long)&c));
    V(if_nametoindex("eth0") == 2 && if_indextoname(2, b) && !strcmp(b, "eth0"));
    struct if_nameindex *t = if_nameindex();
    V(t && t[1].if_index == 2 && !strcmp(t[1].if_name, "eth0") && !t[2].if_index);
    if_freenameindex(t);
    int s = socket(AF_INET, SOCK_DGRAM, 0), oui = 1;
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET; a.sin_port = htons(9); a.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    V(sendto(s, "x", 1, 0, (struct sockaddr *)&a, sizeof a) == -1 && errno == EACCES);
    inet_pton(AF_INET, "10.0.2.255", &a.sin_addr);
    V(sendto(s, "x", 1, 0, (struct sockaddr *)&a, sizeof a) == -1 && errno == EACCES);
    V(!setsockopt(s, SOL_SOCKET, SO_BROADCAST, &oui, sizeof oui) && sendto(s, "x", 1, 0, (struct sockaddr *)&a, sizeof a) == 1);
    close(s);
    memset(&c, 0, sizeof c);
    V(!syscall(SYS_ioctl, d, RESEAU_POSE_IP, (long)&c) && !if_nametoindex("eth0"));
    close(d);
}

int main(void)
{
    signal(SIGPIPE, SIG_IGN);
    droits();
    groupes();
    terminaux();
    getty();
    init_lance_getty();
    noms();
    ipv6();
    interfaces();
    printf("essai_systeme : %d/%d\n", total - echecs, total);
    return echecs != 0;
}
