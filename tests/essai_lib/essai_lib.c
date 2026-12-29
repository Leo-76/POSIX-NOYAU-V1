/* essais des bibliotheques libcodec, libjson, libini, libv7, libutil, libsbuf,
   libmd et libexecinfo, de <sys/tree.h>, de sys/gnu/linux, et des ajouts de la libc venus de l'usage BSD, dans le noyau */
#include <libc.h>
#include <sys/mman.h>
#include <codec.h>
#include <ini.h>
#include <json.h>
#include <v7.h>
#include <mp.h>
#include <dbm.h>
#include <setjmp.h>
#include <sys/ioctl.h>
#include <err.h>
#include <getopt.h>
#include <sys/queue.h>
#include <sys/event.h>
#include <mach/mach_host.h>
#include <mach/message.h>
#include <mach/gsync.h>
#include <mach/pc_sample.h>
#include <sys/mman.h>
#include <pthread.h>
#include <unistd.h>
#include <mach/port_info.h>
#include <mach/vm.h>
#include <sys/sysctl.h>
#include <libutil.h>
#include <sbuf.h>
#include <md5.h>
#include <sha.h>
#include <sha256.h>
#include <sha512.h>
#include <execinfo.h>
#include <sys/tree.h>
#include <sys/reboot.h>
#include <poll.h>
#include <unistd.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <sys/file.h>
#include <sys/inotify.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/sem.h>
#include <sys/sendfile.h>
#include <sys/signalfd.h>
#include <sys/socket.h>
#include <sys/sysinfo.h>
#include <sys/time.h>
#include <sys/timerfd.h>
#include <sys/uio.h>
#include <sys/xattr.h>

static int total, bons;
static void v(const char *nom, int ok)
{
    total++;
    bons += ok;
    if (!ok) printf("ECHEC %s\n", nom);
}

static void codages(void)
{
    static const char *const clair[] = { "", "f", "fo", "foo", "foob", "fooba", "foobar" };
    static const char *const code[] = { "", "Zg==", "Zm8=", "Zm9v", "Zm9vYg==", "Zm9vYmE=", "Zm9vYmFy" };
    char t[64], s[64];
    for (int i = 0; i < 7; i++) {
        size_t n = strlen(clair[i]);
        v("base64_code", base64_code(clair[i], n, t) == strlen(code[i]) && !strcmp(t, code[i]));
        v("base64_decode", base64_decode(code[i], strlen(code[i]), s) == (long)n && !memcmp(s, clair[i], n));
    }
    v("base64 : longueur", base64_decode("Zm9", 3, s) == -1);
    v("base64 : caractere", base64_decode("Zm!v", 4, s) == -1);
    v("base64 : bourrage au milieu", base64_decode("Zg==Zg==", 8, s) == -1);
    v("base64 : bits caches", base64_decode("Zh==", 4, s) == -1);
    unsigned char octets[256], retour[256];
    static char long_[HEXA_PLACE(256)];
    for (int i = 0; i < 256; i++) octets[i] = (unsigned char)i;
    v("base64 : 256 octets", base64_decode(long_, base64_code(octets, 256, long_), retour) == 256 && !memcmp(octets, retour, 256));
    v("hexa_code", hexa_code("\x00\x7f\xff", 3, t) == 6 && !strcmp(t, "007fff"));
    v("hexa : aller et retour", hexa_decode(long_, hexa_code(octets, 256, long_), retour) == 256 && !memcmp(octets, retour, 256));
    v("hexa : majuscules", hexa_decode("4AfF", 4, s) == 2 && s[0] == 0x4a && (unsigned char)s[1] == 0xff);
    v("hexa : incorrect", hexa_decode("0g", 2, s) == -1 && hexa_decode("0", 1, s) == -1);
    v("crc32 : valeur de controle", crc32_ajoute(0, "123456789", 9) == 0xCBF43926u);
    v("crc32 : en deux fois", crc32_ajoute(crc32_ajoute(0, "1234", 4), "56789", 5) == 0xCBF43926u);
}

static int incorrect(const char *t)
{
    size_t ou;
    struct json *j = json_analyse(t, &ou);
    json_libere(j);
    return !j;
}

static void essais_json(void)
{
    size_t ou = 0;
    struct json *j = json_analyse(" {\"a\": {\"b\": [1, -2.5e3, true, null]}, \"s\": \"x\\ny\\u00e9\\ud83d\\ude00\"} ", &ou);
    v("json : analyse", j != NULL);
    const struct json *e = json_cherche(j, "a.b.1");
    v("json : nombre tel qu'ecrit", e && e->genre == JSON_NOMBRE && !strcmp(e->texte, "-2.5e3"));
    e = json_cherche(j, "a.b.2");
    v("json : booleen", e && e->genre == JSON_BOOLEEN && e->vrai);
    e = json_cherche(j, "a.b.3");
    v("json : nul", e && e->genre == JSON_NUL);
    e = json_cherche(j, "s");
    v("json : echappements en UTF-8", e && !strcmp(e->texte, "x\ny\xc3\xa9\xf0\x9f\x98\x80"));
    v("json : chemin absent", !json_cherche(j, "a.c") && !json_cherche(j, "a.b.9") && !json_cherche(j, "a.b.x") && !json_cherche(j, "s.t"));
    char *texte = NULL;
    size_t n = 0;
    FILE *f = open_memstream(&texte, &n);
    json_ecrit(json_cherche(j, "a"), f, 0);
    fclose(f);
    v("json : ecriture", texte && !strcmp(texte, "{\"b\":[1,-2.5e3,true,null]}"));
    free(texte);
    json_libere(j);
    v("json : refus", incorrect("") && incorrect("[1,]") && incorrect("{\"a\" 1}") && incorrect("{a:1}") && incorrect("01")
      && incorrect("\"abc") && incorrect("[1] 2") && incorrect("\"\\x\"") && incorrect("\"\\ud800\"") && incorrect("1.") && incorrect("tru"));
    static char profond[2 * JSON_PROFONDEUR + 3];
    memset(profond, '[', JSON_PROFONDEUR); memset(profond + JSON_PROFONDEUR, ']', JSON_PROFONDEUR);
    v("json : profondeur permise", !incorrect(profond));
    memset(profond, '[', JSON_PROFONDEUR + 1); memset(profond + JSON_PROFONDEUR + 1, ']', JSON_PROFONDEUR + 1);
    v("json : trop profond", incorrect(profond));
    v("json : position de la faute", !json_analyse("[1, x]", &ou) && ou == 4);
}

static void essais_ini(void)
{
    const char *chemin = "/tmp/essai.ini";
    char val[32];
    FILE *f = fopen(chemin, "w");
    fputs("# commentaire\n nom = un deux \n[reseau]\n; autre\nport=80\nport = 8080\nvide=\n", f);
    fclose(f);
    v("ini : hors section", !ini_cherche(chemin, "", "nom", val, sizeof val) && !strcmp(val, "un deux"));
    v("ini : la derniere valeur", !ini_cherche(chemin, "reseau", "port", val, sizeof val) && !strcmp(val, "8080"));
    v("ini : valeur vide", !ini_cherche(chemin, "reseau", "vide", val, sizeof val) && !*val);
    v("ini : absent", ini_cherche(chemin, "reseau", "nom", val, sizeof val) == 1);
    f = fopen(chemin, "w"); fputs("a=1\nsans egal\n", f); fclose(f);
    v("ini : ligne incorrecte", ini_cherche(chemin, "", "a", val, sizeof val) == -1);
    unlink(chemin);
    v("ini : fichier absent", ini_cherche(chemin, "", "a", val, sizeof val) == -1);
}

static int vaut(MINT *a, const char *s)
{
    char *t = mtos(a);
    int ok = !strcmp(t, s);
    free(t);
    return ok;
}
static void essais_v7(void)
{
    /* references obtenues avec le crypt() de la machine qui construit */
    v("crypt 1", !strcmp(crypt("password", "ab"), "abJnggxhB/yWI"));
    v("crypt 2", !strcmp(crypt("secret", "Zz"), "ZzU3r240Q6iws"));
    int point, neg;
    v("ecvt", !strcmp(ecvt(-3.14159, 4, &point, &neg), "3142") && point == 1 && neg);
    v("fcvt", !strcmp(fcvt(12.345678, 2, &point, &neg), "1235") && point == 2 && !neg);
    char t[64];
    v("gcvt", !strcmp(gcvt(0.5, 3, t), "0.5"));
    long l[2] = { 0x123456, -2 }, r[2];
    char trois[6];
    ltol3(trois, l, 2);
    l3tol(r, trois, 2);
    v("l3tol et ltol3", r[0] == 0x123456 && r[1] == 0xfffffe);
    FILE *f = fopen("/tmp/mot", "w");
    putw(-12345, f);
    fclose(f);
    f = fopen("/tmp/mot", "r");
    v("putw et getw", getw(f) == -12345 && getw(f) == EOF);
    fclose(f);
    v("index et rindex", index("abcb", 'b')[1] == 'c' && !rindex("abcb", 'b')[1]);
    struct timeb tb;
    v("ftime", !ftime(&tb) && tb.time > 0 && tb.millitm < 1000);

    MINT *a = stom("123456789012345678901234567890"), *b = stom("-987654321"), *c = itom(0), *q = itom(0), *reste = itom(0);
    madd(a, b, c);
    v("mp : somme", vaut(c, "123456789012345678900246913569"));
    mult(a, b, c);
    v("mp : produit", vaut(c, "-121932631124828532112482853211126352690"));
    mdiv(c, b, q, reste);
    v("mp : quotient", !mcmp(q, a) && vaut(reste, "0"));
    mdiv(a, b, q, reste);
    mult(q, b, c);
    madd(c, reste, c);
    v("mp : division avec reste", !mcmp(c, a));
    MINT *deux = itom(2), *cent = itom(100), *m = itom(1000007);
    rpow(deux, 100, c);
    v("mp : puissance", vaut(c, "1267650600228229401496703205376"));
    msqrt(c, q, reste);
    v("mp : racine", vaut(q, "1125899906842624") && vaut(reste, "0"));
    mpow(deux, cent, m, c);
    MINT *d = itom(0);
    rpow(deux, 100, d);
    mdiv(d, m, q, reste);
    v("mp : puissance modulaire", !mcmp(c, reste));
    MINT *x = itom(462), *y = itom(1071);
    gcd(x, y, c);
    v("mp : pgcd", vaut(c, "21"));

    v("dbm : ouverture", !dbminit("/tmp/essaidbm"));
    datum cle = { "nom", 3 }, val = { "valeur", 6 };
    v("dbm : range", !store(cle, val));
    datum lu = fetch(cle);
    v("dbm : relit", lu.dsize == 6 && !memcmp(lu.dptr, "valeur", 6));
    v("dbm : premiere cle", firstkey().dsize == 3);
    v("dbm : efface", !delete(cle) && !fetch(cle).dptr);
    dbmclose();
}
static int saute(void)
{
    static jmp_buf ici;
    int r = _setjmp(ici);
    if (!r) _longjmp(ici, 7);
    return r;
}
static void essais_posix(void)
{
    v("toascii", toascii(0xc1) == 0x41 && _toupper('q') == 'Q' && _tolower('Q') == 'q');
    v("_setjmp", saute() == 7);
    char *t = tempnam("/tmp", "essai");
    v("tempnam", t && !strncmp(t, "/tmp/essai", 10) && access(t, F_OK));
    free(t);
    struct sigaction a;
    v("siginterrupt", !siginterrupt(SIGUSR1, 0) && !sigaction(SIGUSR1, NULL, &a) && (a.sa_flags & SA_RESTART));
    v("siginterrupt oui", !siginterrupt(SIGUSR1, 1) && !sigaction(SIGUSR1, NULL, &a) && !(a.sa_flags & SA_RESTART));
    int fd = open("/dev/null", O_RDONLY);
    errno = 0;
    v("ioctl", ioctl(fd, 0x9999, 0) == -1 && errno);
    close(fd);
}
struct noeud {
    int n;
    SLIST_ENTRY(noeud) s;
    STAILQ_ENTRY(noeud) f;
    LIST_ENTRY(noeud) l;
    TAILQ_ENTRY(noeud) t;
};
/* les numeros ecrits a la suite, pour comparer l'ordre d'un parcours */
#define ORDRE(PARCOURS) ({ long r_ = 0; struct noeud *x; PARCOURS r_ = r_ * 10 + x->n; r_; })

static void essais_files(void)
{
    struct noeud n[6], *x, *apres;
    for (int i = 0; i < 6; i++) n[i].n = i;

    SLIST_HEAD(, noeud) s = SLIST_HEAD_INITIALIZER(s);
    v("SLIST : vide", SLIST_EMPTY(&s));
    SLIST_INSERT_HEAD(&s, &n[1], s);
    SLIST_INSERT_HEAD(&s, &n[2], s);
    SLIST_INSERT_AFTER(&n[2], &n[3], s);
    v("SLIST : insertions", ORDRE(SLIST_FOREACH(x, &s, s)) == 231);
    SLIST_REMOVE(&s, &n[3], noeud, s);
    v("SLIST : retrait au milieu", ORDRE(SLIST_FOREACH(x, &s, s)) == 21);
    SLIST_REMOVE_HEAD(&s, s);
    v("SLIST : retrait en tete", SLIST_FIRST(&s) == &n[1] && !SLIST_NEXT(&n[1], s));

    STAILQ_HEAD(, noeud) f = STAILQ_HEAD_INITIALIZER(f);
    STAILQ_INSERT_TAIL(&f, &n[1], f);
    STAILQ_INSERT_TAIL(&f, &n[2], f);
    STAILQ_INSERT_HEAD(&f, &n[3], f);
    v("STAILQ : ajouts", ORDRE(STAILQ_FOREACH(x, &f, f)) == 312);
    STAILQ_FOREACH_SAFE(x, &f, f, apres) STAILQ_REMOVE_HEAD(&f, f);
    STAILQ_INSERT_TAIL(&f, &n[4], f);
    v("STAILQ : videe puis reprise", ORDRE(STAILQ_FOREACH(x, &f, f)) == 4);

    LIST_HEAD(, noeud) l;
    LIST_INIT(&l);
    LIST_INSERT_HEAD(&l, &n[1], l);
    LIST_INSERT_HEAD(&l, &n[2], l);
    LIST_INSERT_AFTER(&n[1], &n[3], l);
    LIST_INSERT_BEFORE(&n[2], &n[4], l);
    v("LIST : insertions", ORDRE(LIST_FOREACH(x, &l, l)) == 4213);
    LIST_REMOVE(&n[1], l);
    LIST_REMOVE(&n[4], l);
    v("LIST : retraits", ORDRE(LIST_FOREACH(x, &l, l)) == 23);
    LIST_FOREACH_SAFE(x, &l, l, apres) LIST_REMOVE(x, l);
    v("LIST : videe", LIST_EMPTY(&l));

    TAILQ_HEAD(file, noeud) t = TAILQ_HEAD_INITIALIZER(t);
    TAILQ_INSERT_TAIL(&t, &n[1], t);
    TAILQ_INSERT_HEAD(&t, &n[2], t);
    TAILQ_INSERT_TAIL(&t, &n[3], t);
    TAILQ_INSERT_AFTER(&t, &n[3], &n[4], t);
    TAILQ_INSERT_BEFORE(&n[2], &n[5], t);
    v("TAILQ : insertions", ORDRE(TAILQ_FOREACH(x, &t, t)) == 52134);
    v("TAILQ : a rebours", ORDRE(TAILQ_FOREACH_REVERSE(x, &t, file, t)) == 43125);
    v("TAILQ : voisins", TAILQ_LAST(&t, file) == &n[4] && TAILQ_PREV(&n[2], file, t) == &n[5] && !TAILQ_PREV(&n[5], file, t));
    TAILQ_REMOVE(&t, &n[5], t);
    TAILQ_REMOVE(&t, &n[1], t);
    TAILQ_REMOVE(&t, &n[4], t);
    v("TAILQ : retraits", ORDRE(TAILQ_FOREACH(x, &t, t)) == 23 && ORDRE(TAILQ_FOREACH_REVERSE(x, &t, file, t)) == 32);
    TAILQ_FOREACH_SAFE(x, &t, t, apres) TAILQ_REMOVE(&t, x, t);
    TAILQ_INSERT_TAIL(&t, &n[0], t);
    v("TAILQ : videe puis reprise", TAILQ_FIRST(&t) == &n[0] && TAILQ_LAST(&t, file) == &n[0]);
}

static void essais_chaines(void)
{
    char t[] = "a,,b;c", *s = t;
    v("strsep : premier champ", !strcmp(strsep(&s, ",;"), "a"));
    v("strsep : champ vide", !strcmp(strsep(&s, ",;"), ""));
    v("strsep : suite", !strcmp(strsep(&s, ",;"), "b") && !strcmp(strsep(&s, ",;"), "c"));
    v("strsep : fin", !s && !strsep(&s, ",;"));
    const char *m = "Le Petit Noyau";
    v("strcasestr : trouve", strcasestr(m, "petit") == m + 3 && strcasestr(m, "NOYAU") == m + 9);
    v("strcasestr : absent", !strcasestr(m, "noyaux"));
    v("strcasestr : motif vide", strcasestr(m, "") == m);
}

static const struct option longues[] = {
    { "nombre", required_argument, NULL, 'n' },
    { "verbeux", no_argument, NULL, 'v' },
    { "version", no_argument, NULL, 'V' },
    { "couleur", optional_argument, NULL, 'c' },
    { NULL, 0, NULL, 0 }
};

/* les reponses de getopt_long mises bout a bout : lettre puis argument */
static const char *analyse(char **av, const char *courtes)
{
    static char r[128];
    int ac = 0, c, n = 0;
    while (av[ac]) ac++;
    optind = 0;
    while ((c = getopt_long(ac, av, courtes, longues, NULL)) != -1)
        n += snprintf(r + n, sizeof r - n, "%c%s ", c == 1 ? '=' : c, optarg ? optarg : "");
    r[n] = 0;
    return r;
}

static void essais_options(void)
{
    opterr = 0;
    char *a[] = { "p", "--nombre=3", "--nombre", "4", "-n5", "-v", "--verbeux", NULL };
    v("getopt_long : formes", !strcmp(analyse(a, "n:v"), "n3 n4 n5 v v ") && optind == 7);
    char *b[] = { "p", "un", "-v", "deux", "--nombre", "7", "trois", "-vn", "8", "--", "-v", NULL };
    v("getopt_long : options apres les arguments", !strcmp(analyse(b, "n:v"), "v n7 v n8 "));
    v("getopt_long : arguments repousses dans l'ordre", optind == 7 && !strcmp(b[7], "un") && !strcmp(b[8], "deux")
      && !strcmp(b[9], "trois") && !strcmp(b[10], "-v") && !strcmp(b[6], "--"));
    char *c[] = { "p", "-v", "un", "-v", NULL };
    v("getopt_long : + arrete au premier argument", !strcmp(analyse(c, "+v"), "v ") && optind == 2);
    v("getopt_long : - rend les arguments", !strcmp(analyse(c, "-v"), "v =un v "));
    char *d[] = { "p", "--coul", "--couleur=bleu", "--verb", NULL };
    v("getopt_long : abreviations et argument facultatif", !strcmp(analyse(d, "v"), "c cbleu v "));
    char *e[] = { "p", "--ver", "--rien", "--verbeux=1", "--nombre", NULL };
    v("getopt_long : refus", !strcmp(analyse(e, "v"), "? ? ? ? "));
    v("getopt_long : argument manquant avec :", !strcmp(analyse(e, ":v"), "? ? ? : ") && optopt == 'n');
    int drapeau = 0, rang = -1;
    const struct option f[] = { { "oui", no_argument, &drapeau, 42 }, { NULL, 0, NULL, 0 } };
    char *g[] = { "p", "--oui", NULL };
    optind = 0;
    v("getopt_long : drapeau et rang", getopt_long(2, g, "", f, &rang) == 0 && drapeau == 42 && rang == 0);
    opterr = 1;
    optind = 0;
}

/* ce que le fils ecrit sur sa sortie d'erreur, et son code de retour */
static int ecrit(void (*quoi)(void), const char *attendu, int code)
{
    int p[2], etat;
    char t[256];
    if (pipe(p)) return 0;
    fflush(stdout);
    pid_t fils = fork();
    if (!fils) { dup2(p[1], 2); close(p[0]); close(p[1]); quoi(); _exit(0); }
    close(p[1]);
    size_t n = 0;
    ssize_t r;
    while (n < sizeof t - 1 && (r = read(p[0], t + n, sizeof t - 1 - n)) > 0) n += r;
    t[n] = 0;
    close(p[0]);
    waitpid(fils, &etat, 0);
    return !strcmp(t, attendu) && WIFEXITED(etat) && WEXITSTATUS(etat) == code;
}
static void dit_warn(void) { errno = ENOENT; warn("fichier %s", "x"); }
static void dit_warnx(void) { warnx("%d fois", 2); warnx(NULL); errno = EACCES; warn(NULL); }
static void dit_err(void) { errno = EACCES; err(3, "ouvrir"); }
static void dit_errx(void) { errx(4, "fin"); }

static void essais_err(void)
{
    __nom_prog = "/bin/essai_lib";           /* seul le dernier nom doit paraitre */
    char t[128];
    snprintf(t, sizeof t, "essai_lib: fichier x: %s\n", strerror(ENOENT));
    v("warn", ecrit(dit_warn, t, 0));
    snprintf(t, sizeof t, "essai_lib: 2 fois\nessai_lib: \nessai_lib: %s\n", strerror(EACCES));
    v("warnx et format nul", ecrit(dit_warnx, t, 0));
    snprintf(t, sizeof t, "essai_lib: ouvrir: %s\n", strerror(EACCES));
    v("err", ecrit(dit_err, t, 3));
    v("errx", ecrit(dit_errx, "essai_lib: fin\n", 4));
}

static void essai_daemon(void)
{
    int p[2], etat;
    char r = 0;
    if (pipe(p)) { v("daemon : tube", 0); return; }
    fflush(stdout);
    pid_t fils = fork();
    if (!fils) {
        close(p[0]);
        if (daemon(0, 0)) _exit(1);
        char ici[64];
        struct stat nul, flux;
        int ok = getsid(0) == getpid() && getcwd(ici, sizeof ici) && !strcmp(ici, "/") && !stat("/dev/null", &nul);
        for (int fd = 0; fd <= 2; fd++) ok = ok && !fstat(fd, &flux) && flux.st_mode == nul.st_mode && flux.st_rdev == nul.st_rdev;
        write(p[1], ok ? "o" : "n", 1);
        _exit(0);
    }
    close(p[1]);
    waitpid(fils, &etat, 0);
    v("daemon : le pere s'arrete", WIFEXITED(etat) && !WEXITSTATUS(etat));
    v("daemon : session, dossier et flux", read(p[0], &r, 1) == 1 && r == 'o');
    close(p[0]);
}

static int attend(int kq, struct kevent *e, int ms)
{
    struct timespec t = { ms / 1000, ms % 1000 * 1000000 };
    return kevent(kq, NULL, 0, e, 1, &t);
}
static int pose(int kq, unsigned long ident, int filtre, int drapeaux, unsigned fd, long donnee)
{
    struct kevent c;
    EV_SET(&c, ident, filtre, drapeaux, fd, donnee, NULL);
    return kevent(kq, &c, 1, NULL, 0, NULL);
}

static void essais_kqueue(void)
{
    struct kevent e, c;
    char t[16];
    int p[2], q = kqueue(), moi = 0;
    pipe(p);
    v("kqueue", q >= 0);
    v("kqueue : surveiller", !pose(q, p[0], EVFILT_READ, EV_ADD, 0, 0));
    v("kqueue : tube vide", !attend(q, &e, 0));
    write(p[1], "abc", 3);
    v("kqueue : lecture prete", attend(q, &e, 0) == 1 && e.ident == (unsigned long)p[0] && e.filter == EVFILT_READ && e.data == 3);
    v("kqueue : niveau, signale a nouveau", attend(q, &e, 0) == 1);
    pose(q, p[0], EVFILT_READ, EV_ADD | EV_CLEAR, 0, 0);
    v("kqueue : EV_CLEAR une fois", attend(q, &e, 0) == 1 && !attend(q, &e, 0));
    read(p[0], t, 3);
    attend(q, &e, 0);
    write(p[1], "d", 1);
    v("kqueue : EV_CLEAR au retour", attend(q, &e, 0) == 1 && e.data == 1);
    pose(q, p[0], EVFILT_READ, EV_DISABLE, 0, 0);
    write(p[1], "e", 1);
    v("kqueue : EV_DISABLE", !attend(q, &e, 0));
    pose(q, p[0], EVFILT_READ, EV_ADD | EV_ENABLE | EV_ONESHOT, 0, 0);
    v("kqueue : EV_ONESHOT", attend(q, &e, 0) == 1 && !attend(q, &e, 0));
    v("kqueue : condition absente", pose(q, p[0], EVFILT_READ, EV_DELETE, 0, 0) < 0 && errno == ENOENT);

    pose(q, p[1], EVFILT_WRITE, EV_ADD, 0, 0);
    v("kqueue : ecriture possible", attend(q, &e, 0) == 1 && e.filter == EVFILT_WRITE && e.data > 0);
    v("kqueue : EV_DELETE", !pose(q, p[1], EVFILT_WRITE, EV_DELETE, 0, 0) && !attend(q, &e, 0));

    read(p[0], t, sizeof t);
    pose(q, p[0], EVFILT_READ, EV_ADD, 0, 0);
    close(p[1]);
    v("kqueue : fin du tube", attend(q, &e, 0) == 1 && (e.flags & EV_EOF) && e.data == 0);
    close(p[0]);
    v("kqueue : fermer retire", !attend(q, &e, 0));

    pose(q, 7, EVFILT_TIMER, EV_ADD, 0, 50);
    v("kqueue : minuteur pas encore", !attend(q, &e, 0));
    v("kqueue : minuteur", attend(q, &e, 2000) == 1 && e.ident == 7 && e.filter == EVFILT_TIMER && e.data >= 1);
    v("kqueue : minuteur periodique", attend(q, &e, 2000) == 1 && e.ident == 7);
    pose(q, 7, EVFILT_TIMER, EV_DELETE, 0, 0);

    pose(q, 1, EVFILT_USER, EV_ADD | EV_CLEAR, 0, 0);
    v("kqueue : signal volontaire au repos", !attend(q, &e, 0));
    pose(q, 1, EVFILT_USER, 0, NOTE_TRIGGER | 5, 0);
    v("kqueue : signal volontaire", attend(q, &e, 0) == 1 && e.filter == EVFILT_USER && e.fflags == 5 && !attend(q, &e, 0));

    int f = open("/tmp/kq", O_RDWR | O_CREAT | O_TRUNC, 0600);
    write(f, "0123456789", 10);
    lseek(f, 4, SEEK_SET);
    pose(q, f, EVFILT_READ, EV_ADD, 0, 0);
    v("kqueue : fichier, octets restants", attend(q, &e, 0) == 1 && e.data == 6);
    close(f);
    unlink("/tmp/kq");

    v("kqueue : descripteur ferme", pose(q, 40, EVFILT_READ, EV_ADD, 0, 0) < 0 && errno == EBADF);
    v("kqueue : filtre inconnu", pose(q, 0, -99, EV_ADD, 0, 0) < 0 && errno == EINVAL);
    EV_SET(&c, 40, EVFILT_READ, EV_ADD, 0, 0, NULL);
    v("kqueue : erreur rendue en evenement", kevent(q, &c, 1, &e, 1, NULL) == 1 && (e.flags & EV_ERROR) && e.data == EBADF);
    v("kqueue : ni read ni write", read(q, t, 1) < 0 && write(q, t, 1) < 0 && lseek(q, 0, SEEK_CUR) < 0);
    struct stat st;
    v("kqueue : fstat", !fstat(q, &st) && !S_ISREG(st.st_mode));
    fflush(stdout);
    pid_t fils = fork();
    if (!fils) _exit(!(attend(q, &e, 0) < 0 && errno == EBADF));
    waitpid(fils, &moi, 0);
    v("kqueue : pas heritee", WIFEXITED(moi) && !WEXITSTATUS(moi));
    close(q);
    int n = 0, qs[40];
    while (n < 40 && (qs[n] = kqueue()) >= 0) n++;
    v("kqueue : table pleine", n == 16 && errno == ENFILE);
    while (n) close(qs[--n]);
    v("kqueue : places rendues", (q = kqueue()) >= 0 && !close(q));
}

static void essai_charge(void)
{
    struct host_load_info h;
    mach_msg_type_number_t n = HOST_LOAD_INFO_COUNT;
    double c[4] = { -1, -1, -1, -1 };
    v("getloadavg : trois valeurs", getloadavg(c, 4) == 3 && c[0] >= 0 && c[1] >= 0 && c[2] >= 0 && c[3] == -1);
    v("getloadavg : une valeur ou aucune", getloadavg(c, 1) == 1 && !getloadavg(c, 0) && getloadavg(c, -1) < 0);
    /* occuper le processeur pendant plus de deux releves */
    for (time_t fin = time(NULL) + 12; time(NULL) < fin; ) { }
    v("charge : monte quand le processeur travaille", getloadavg(c, 3) == 3 && c[0] > 0.1 && c[0] >= c[2]);
    v("charge : host_statistics", host_statistics(mach_host_self(), HOST_LOAD_INFO, (host_info_t)&h, &n) == KERN_SUCCESS
      && n == HOST_LOAD_INFO_COUNT && h.avenrun[0] > 100 && h.mach_factor[0] < LOAD_SCALE && h.mach_factor[0] > 0);
}

struct envoi { mach_msg_header_t h; char texte[32]; };

static mach_msg_return_t poste(mach_port_t dest, mach_port_t reponse, int id, const char *texte)
{
    struct envoi m = { { 0, sizeof m, dest, reponse, 0, id }, "" };
    strncpy(m.texte, texte, sizeof m.texte - 1);
    return mach_msg(&m.h, MACH_SEND_MSG | MACH_SEND_TIMEOUT, sizeof m, 0, 0, 0, 0);
}
static mach_msg_return_t releve(mach_port_t port, struct envoi *m, unsigned ms)
{
    return mach_msg(&m->h, MACH_RCV_MSG | MACH_RCV_TIMEOUT, 0, sizeof *m, port, ms, 0);
}

static void essais_mach(void)
{
    mach_port_t p = 0, q = 0, t;
    struct envoi m;
    int etat = 0;
    errno = 0;
    v("mach : port", mach_port_allocate(mach_task_self(), MACH_PORT_RIGHT_RECEIVE, &p) == KERN_SUCCESS && p);
    v("mach : droit refuse", mach_port_allocate(mach_task_self(), 0, &q) == KERN_INVALID_ARGUMENT);
    v("mach : rien a recevoir", releve(p, &m, 20) == MACH_RCV_TIMED_OUT);
    v("mach : envoi", poste(p, 0, 42, "bonjour") == MACH_MSG_SUCCESS);
    v("mach : reception", releve(p, &m, 0) == MACH_MSG_SUCCESS && m.h.msgh_id == 42 && m.h.msgh_local_port == p
      && m.h.msgh_voucher_port == (unsigned)getpid() && !strcmp(m.texte, "bonjour"));
    for (int i = 0; i < MACH_PORT_QLIMIT; i++) poste(p, 0, i, "x");
    v("mach : file pleine", poste(p, 0, 9, "x") == MACH_SEND_TIMED_OUT);
    int ordre = 1;
    for (int i = 0; i < MACH_PORT_QLIMIT; i++) ordre &= releve(p, &m, 0) == MACH_MSG_SUCCESS && m.h.msgh_id == i;
    v("mach : ordre d'arrivee", ordre);
    poste(p, 0, 7, "long");
    v("mach : tampon trop petit, message garde", mach_msg(&m.h, MACH_RCV_MSG, 0, sizeof m.h, p, 0, 0) == MACH_RCV_TOO_LARGE
      && releve(p, &m, 0) == MACH_MSG_SUCCESS && m.h.msgh_id == 7);
    v("mach : en-tete trop court", mach_msg(&m.h, MACH_SEND_MSG, 8, 0, 0, 0, 0) == MACH_SEND_MSG_TOO_SMALL);
    v("mach : message trop grand", mach_msg(&m.h, MACH_SEND_MSG, MACH_MSG_SIZE_MAX + 1, 0, 0, 0, 0) == MACH_SEND_TOO_LARGE);
    v("mach : port inconnu", poste(999999, 0, 1, "") == MACH_SEND_INVALID_DEST && releve(999999, &m, 0) == MACH_RCV_INVALID_NAME);
    v("mach : annuaire", bootstrap_register(mach_task_self(), "essai.echo", p) == KERN_SUCCESS
      && bootstrap_look_up(mach_task_self(), "essai.echo", &t) == KERN_SUCCESS && t == p);
    q = mach_reply_port();
    v("mach : nom deja pris", bootstrap_register(mach_task_self(), "essai.echo", q) == KERN_NAME_EXISTS);
    v("mach : nom absent", bootstrap_look_up(mach_task_self(), "essai.rien", &t) == KERN_INVALID_NAME);

    /* demande et reponse entre deux processus */
    fflush(stdout);
    pid_t fils = fork();
    if (!fils) {
        mach_port_t serveur, r = mach_reply_port();
        int ok = bootstrap_look_up(mach_task_self(), "essai.echo", &serveur) == KERN_SUCCESS;
        ok = ok && releve(serveur, &m, 0) == MACH_RCV_INVALID_NAME;             /* pas a nous */
        ok = ok && mach_port_destroy(mach_task_self(), serveur) == KERN_INVALID_RIGHT;
        ok = ok && poste(serveur, r, 1, "question") == MACH_MSG_SUCCESS;
        ok = ok && releve(r, &m, 2000) == MACH_MSG_SUCCESS && !strcmp(m.texte, "reponse");
        _exit(!ok);
    }
    int recu = releve(p, &m, 2000) == MACH_MSG_SUCCESS && !strcmp(m.texte, "question") && m.h.msgh_voucher_port == (unsigned)fils;
    v("mach : demande d'un autre processus", recu);
    mach_port_t retour = m.h.msgh_remote_port;
    v("mach : reponse", recu && poste(retour, 0, 2, "reponse") == MACH_MSG_SUCCESS);
    waitpid(fils, &etat, 0);
    v("mach : droits du fils", WIFEXITED(etat) && !WEXITSTATUS(etat));
    v("mach : port mort avec son processus", poste(retour, 0, 3, "") == MACH_SEND_INVALID_DEST);

    fils = fork();
    if (!fils) _exit(!(!setuid(1000) && poste(p, 0, 4, "") == MACH_SEND_INVALID_DEST));
    waitpid(fils, &etat, 0);
    v("mach : autre utilisateur refuse", WIFEXITED(etat) && !WEXITSTATUS(etat));

    v("mach : destruction", mach_port_destroy(mach_task_self(), p) == KERN_SUCCESS && poste(p, 0, 1, "") == MACH_SEND_INVALID_DEST
      && bootstrap_look_up(mach_task_self(), "essai.echo", &t) == KERN_INVALID_NAME);
    mach_port_destroy(mach_task_self(), q);
    mach_port_t tous[40];
    int n = 0;
    while (n < 40 && mach_port_allocate(mach_task_self(), MACH_PORT_RIGHT_RECEIVE, &tous[n]) == KERN_SUCCESS) n++;
    v("mach : table pleine", n == 32);
    while (n) mach_port_destroy(mach_task_self(), tous[--n]);
    v("mach : errno intact", errno == 0);
}

static int humain(long nombre, size_t place, const char *suffixe, int echelle, int drapeaux, const char *attendu)
{
    char t[32] = "";
    int r = humanize_number(t, place, nombre, suffixe, echelle, drapeaux);
    return r == (int)strlen(attendu) && !strcmp(t, attendu);
}
static int etend(const char *texte, uint64_t attendu)
{
    uint64_t n = 0;
    return !expand_number(texte, &n) && n == attendu;
}
static int refuse(const char *texte, int code)
{
    uint64_t n;
    errno = 0;
    return expand_number(texte, &n) == -1 && errno == code;
}
static void essais_tailles(void)
{
    v("humanize : unites", humain(0, 5, "", HN_AUTOSCALE, 0, "0") && humain(1023, 5, "", HN_AUTOSCALE, 0, "1023")
      && humain(1024, 5, "", HN_AUTOSCALE, 0, "1 K") && humain(10, 8, "", HN_AUTOSCALE, HN_B, "10 B"));
    v("humanize : decimale", humain(1536, 6, "", HN_AUTOSCALE, HN_DECIMAL, "1.5 K")
      && humain(-1536, 8, "", HN_AUTOSCALE, HN_DECIMAL, "-1.5 K"));
    v("humanize : passage a l'echelle suivante", humain(1048575, 6, "", HN_AUTOSCALE, HN_DECIMAL, "1.0 M"));
    v("humanize : milliers et CEI", humain(1500000, 8, "", HN_AUTOSCALE, HN_DECIMAL | HN_DIVISOR_1000, "1.5 M")
      && humain(2048, 8, "B", HN_AUTOSCALE, HN_IEC_PREFIXES, "2 KiB") && humain(2048, 8, "B", HN_AUTOSCALE, HN_NOSPACE, "2KB"));
    v("humanize : echelle imposee", humain(3 << 20, 8, "", 2, 0, "3 M"));
    v("humanize : plus grand entier", humain(INT64_MAX, 8, "", HN_AUTOSCALE, HN_DECIMAL, "8.0 E"));
    char t[8];
    v("humanize : echelle demandee", humanize_number(t, 5, 5000000, "", HN_GETSCALE, 0) == 2);
    v("humanize : refus", humanize_number(t, 2, 12345, "", HN_AUTOSCALE, 0) == -1
      && humanize_number(t, 8, 1, "", 7, 0) == -1
      && humanize_number(t, 8, 1, "", HN_AUTOSCALE, HN_DIVISOR_1000 | HN_IEC_PREFIXES) == -1);
    v("expand_number : unites", etend("5b", 5) && etend("4k", 4096) && etend("2MB", 2 << 20) && etend("1e", 1UL << 60));
    v("expand_number : bases", etend("0x10", 16) && etend("010", 8) && etend("18446744073709551615", UINT64_MAX));
    v("expand_number : refus", refuse("", EINVAL) && refuse("-1", EINVAL) && refuse("12x", EINVAL) && refuse("1kk", EINVAL)
      && refuse("09", EINVAL));
    v("expand_number : debordement", refuse("16e", ERANGE) && refuse("18446744073709551616", ERANGE));
}

static void essais_fparseln(void)
{
    const char *chemin = "/tmp/essai.fp";
    FILE *f = fopen(chemin, "w");
    fputs("a=1 # commentaire\\\ndeux \\\nlignes\n\\# garde\nfin\\\\\n# seul\ndernier \\", f);
    fclose(f);
    static const char *const bruts[] = { "a=1 ", "deux lignes", "\\# garde", "fin\\\\", "", "dernier " };
    static const char *const nets[] = { "a=1 ", "deux lignes", "# garde", "fin\\", "", "dernier " };
    for (int passe = 0; passe < 2; passe++) {
        size_t n = 0, numero = 0;
        int ok = 1;
        f = fopen(chemin, "r");
        for (int i = 0; i < 6; i++) {
            char *l = fparseln(f, &n, &numero, NULL, passe ? FPARSELN_UNESCALL : 0);
            const char *voulu = passe ? nets[i] : bruts[i];
            ok = ok && l && !strcmp(l, voulu) && n == strlen(voulu);
            free(l);
        }
        v(passe ? "fparseln : sans les echappements" : "fparseln : lignes logiques",
          ok && numero == 7 && !fparseln(f, NULL, NULL, NULL, 0));
        fclose(f);
    }
    unlink(chemin);
}

static void essais_pidfile(void)
{
    const char *chemin = "/tmp/essai.pid";
    char t[24] = "";
    int etat, tube[2];
    unlink(chemin);
    struct pidfh *p = pidfile_open(chemin, 0600, NULL);
    v("pidfile : ouverture", p && pidfile_fileno(p) >= 0);
    if (!p) return;
    v("pidfile : ecriture", !pidfile_write(p));
    int fd = open(chemin, O_RDONLY);
    ssize_t n = read(fd, t, sizeof t - 1);
    close(fd);                    /* rend aussi le verrou : fcntl est lie au processus */
    v("pidfile : contenu", n > 0 && atoi(t) == getpid() && !pidfile_write(p));
    fflush(stdout);
    pid_t fils = fork();
    if (!fils) {
        pid_t autre = 0;
        struct pidfh *q = pidfile_open(chemin, 0600, &autre);
        _exit(!(!q && errno == EEXIST && autre == getppid()));
    }
    waitpid(fils, &etat, 0);
    v("pidfile : deja pris", WIFEXITED(etat) && !WEXITSTATUS(etat));
    v("pidfile : retrait", !pidfile_remove(p) && access(chemin, F_OK));

    /* comme apres daemon() : le pere ouvre et s'arrete, le petit-fils ecrit */
    if (pipe(tube)) return;
    fflush(stdout);
    fils = fork();
    if (!fils) {
        struct pidfh *q = pidfile_open(chemin, 0600, NULL);
        if (!q) _exit(1);
        pid_t pere = getpid();
        if (!fork()) {
            close(tube[0]);
            while (getppid() == pere) usleep(10000);
            char r = !pidfile_write(q) && !pidfile_remove(q) ? 'o' : 'n';
            write(tube[1], &r, 1);
        }
        _exit(0);
    }
    close(tube[1]);
    waitpid(fils, &etat, 0);
    char r = 0;
    v("pidfile : ecrit par le descendant", read(tube[0], &r, 1) == 1 && r == 'o');
    close(tube[0]);
}

static void essais_pty(void)
{
    struct winsize taille = { .ws_row = 7, .ws_col = 33 }, lue;
    int maitre, etat;
    char nom[32], t[256];
    fflush(stdout);
    pid_t fils = forkpty(&maitre, nom, NULL, &taille);
    if (!fils) {
        int bon = isatty(0) && isatty(1) && isatty(2) && getsid(0) == getpid() && tcgetpgrp(0) == getpid()
            && !tcgetwinsize(0, &lue) && lue.ws_row == 7 && lue.ws_col == 33;
        int tty = open("/dev/tty", O_RDWR);
        char ligne[32] = "";
        ssize_t n = read(0, ligne, sizeof ligne - 1);
        dprintf(tty, "%s:%d:%s", bon ? "bon" : "faux", (int)n, ligne);
        _exit(0);
    }
    v("forkpty : creation", fils > 0 && !strncmp(nom, "/dev/pts/", 9));
    if (fils < 0) return;
    write(maitre, "salut\n", 6);
    size_t n = 0;
    ssize_t r;
    while (n < sizeof t - 1 && (r = read(maitre, t + n, sizeof t - 1 - n)) > 0) {
        n += r;
        t[n] = 0;
        if (strstr(t, "bon:6:salut") || strstr(t, "faux:")) break;
    }
    t[n] = 0;
    waitpid(fils, &etat, 0);
    v("forkpty : terminal de controle du fils", strstr(t, "bon:6:salut") != NULL);
    close(maitre);
    int m, e;
    char recu[8] = "";
    int ok = !openpty(&m, &e, NULL, NULL, NULL);
    v("openpty : passage de donnees", ok && write(e, "ok", 2) == 2 && read(m, recu, sizeof recu) == 2 && !strcmp(recu, "ok"));
    if (ok) close(e), close(m);
}

static void essais_sbuf(void)
{
    char fixe[8];
    struct sbuf s, *a = sbuf_new_auto();
    v("sbuf : automatique", a && !sbuf_len(a) && !*sbuf_data(a));
    for (int i = 0; i < 100; i++) sbuf_printf(a, "%d,", i);
    v("sbuf : croissance", !sbuf_error(a) && sbuf_len(a) == 290 && !strncmp(sbuf_data(a), "0,1,2,", 6)
      && !strcmp(sbuf_data(a) + 284, "98,99,"));
    sbuf_cpy(a, "ab");
    sbuf_cat(a, "cd");
    sbuf_putc(a, 'e');
    sbuf_bcat(a, "fgh", 2);
    sbuf_cat(a, " \n\t ");
    sbuf_trim(a);
    v("sbuf : ajouts et trim", !strcmp(sbuf_data(a), "abcdefg") && sbuf_len(a) == 7);
    v("sbuf : setpos", !sbuf_setpos(a, 3) && !strcmp(sbuf_data(a), "abc") && sbuf_setpos(a, 4) == -1);
    v("sbuf : fin", !sbuf_done(a) && !sbuf_finish(a) && sbuf_done(a) && sbuf_cat(a, "x") == -1 && sbuf_len(a) == 3);
    sbuf_clear(a);
    v("sbuf : reprise", !sbuf_done(a) && !sbuf_cat(a, "x") && !strcmp(sbuf_data(a), "x"));
    sbuf_delete(a);
    v("sbuf : tampon fixe", sbuf_new(&s, fixe, sizeof fixe, SBUF_FIXEDLEN) == &s && !sbuf_cat(&s, "1234567")
      && sbuf_putc(&s, '8') == -1 && sbuf_error(&s) == ENOMEM && sbuf_len(&s) == -1
      && sbuf_finish(&s) == -1 && !strcmp(fixe, "1234567"));
    sbuf_clear(&s);
    v("sbuf : printf tronque", sbuf_printf(&s, "%s", "abcdefghij") == -1 && !strcmp(fixe, "abcdefg"));
    sbuf_delete(&s);
    sbuf_new(&s, fixe, sizeof fixe, SBUF_AUTOEXTEND);
    v("sbuf : depasse le tampon de l'appelant", !sbuf_cat(&s, "abc") && !sbuf_printf(&s, "%s", "defghijklmnop")
      && !sbuf_finish(&s) && sbuf_data(&s) != fixe && !strcmp(sbuf_data(&s), "abcdefghijklmnop"));
    sbuf_delete(&s);
    errno = 0;
    v("sbuf : refus", !sbuf_new(NULL, fixe, 0, 0) && errno == EINVAL);
}

/* empreintes calculees sur la machine qui construit (md5, shasum) */
static void essais_md(void)
{
    static unsigned char d[5000];
    for (int i = 0; i < 5000; i++) d[i] = (unsigned char)(i * 7 + 3);
    const char *chemin = "/tmp/essai.md";
    int fd = open(chemin, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    write(fd, d, sizeof d);
    close(fd);
#define EMPREINTE(NOM, CTX, DEBUT, AJOUTE, END, DONNEES, FICHIER, VIDE, ABC, LONG)          \
    do {                                                                                   \
        CTX c;                                                                             \
        char h[129], *alloue;                                                              \
        v(NOM " : vide", !strcmp(DONNEES("", 0, h), VIDE));                                 \
        v(NOM " : abc", (alloue = DONNEES("abc", 3, NULL)) && !strcmp(alloue, ABC));        \
        free(alloue);                                                                      \
        DEBUT(&c);                                                                         \
        for (size_t i = 0, pas = 1; i < sizeof d; i += pas, pas += 13)                     \
            AJOUTE(&c, d + i, pas < sizeof d - i ? pas : sizeof d - i);                    \
        v(NOM " : par morceaux", !strcmp(END(&c, h), LONG));                               \
        v(NOM " : fichier", FICHIER(chemin, h) && !strcmp(h, LONG) && !FICHIER("/tmp/absent", h)); \
    } while (0)
    EMPREINTE("MD5", MD5_CTX, MD5Init, MD5Update, MD5End, MD5Data, MD5File,
        "d41d8cd98f00b204e9800998ecf8427e", "900150983cd24fb0d6963f7d28e17f72",
        "33d9712cc5eb0bf18a41ed54a908e412");
    EMPREINTE("SHA1", SHA_CTX, SHA1_Init, SHA1_Update, SHA1_End, SHA1_Data, SHA1_File,
        "da39a3ee5e6b4b0d3255bfef95601890afd80709", "a9993e364706816aba3e25717850c26c9cd0d89d",
        "6c0a586b2761ee383bb0e7639c4ed091538442ea");
    EMPREINTE("SHA256", SHA256_CTX, SHA256_Init, SHA256_Update, SHA256_End, SHA256_Data, SHA256_File,
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
        "34398b85297bf7d9dfb59b8d511d8bbb44ab23e891570e4395e7871475fc8afb");
    EMPREINTE("SHA512", SHA512_CTX, SHA512_Init, SHA512_Update, SHA512_End, SHA512_Data, SHA512_File,
        "cf83e1357eefb8bdf1542850d66d8007d620e4050b5715dc83f4a921d36ce9ce47d0d13c5d85f2b0ff8318d2877eec2f63b931bd47417a81a538327af927da3e",
        "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f",
        "a7875d841eb26ba90ecce80cc9b5add3a7c3ea2574fb6a948eec3983862c0b653682fa1cd70220a4cee488f40e8d9ee124715075eae3426c7638efe40bed45a4");
    unlink(chemin);
}

/* les trois fonctions ne doivent etre ni incorporees ni appelees en queue */
static void *pile[8];
static size_t profondeur;
static volatile int retenue;
static void __attribute__((noinline)) fond(void) { profondeur = backtrace(pile, 8); retenue++; }
static void __attribute__((noinline)) milieu(void) { fond(); retenue++; }
static void __attribute__((noinline)) dessus(void) { milieu(); retenue++; }
static int dans(void *adresse, void (*f)(void))
{
    uintptr_t a = (uintptr_t)adresse, b = (uintptr_t)f;
    return a > b && a - b < 128;
}
static void essais_execinfo(void)
{
    errno = 0;
    dessus();
    v("backtrace : les appelants dans l'ordre", profondeur >= 4 && dans(pile[0], fond) && dans(pile[1], milieu)
      && dans(pile[2], dessus) && !errno);
    void *deux[2];
    v("backtrace : limite", backtrace(deux, 2) == 2 && !backtrace(deux, 0));
    char **s = backtrace_symbols(pile, 2), t[32];
    snprintf(t, sizeof t, "0x%016lx", (unsigned long)pile[1]);
    v("backtrace_symbols", s && strlen(s[0]) == 18 && !strcmp(s[1], t));
    free(s);
    int p[2];
    if (pipe(p)) return;
    char lu[64] = "";
    v("backtrace_symbols_fd", !backtrace_symbols_fd(pile, 2, p[1]) && read(p[0], lu, sizeof lu - 1) == 38
      && !strncmp(lu + 19, t, 18) && lu[37] == '\n');
    close(p[0]);
    close(p[1]);
}

struct element {
    int cle;
    RB_ENTRY(element) rb;
    SPLAY_ENTRY(element) sp;
};
static int compare(struct element *a, struct element *b) { return (a->cle > b->cle) - (a->cle < b->cle); }
RB_HEAD(rouges, element);
RB_GENERATE_STATIC(rouges, element, rb, compare)
SPLAY_HEAD(evase, element);
SPLAY_PROTOTYPE(evase, element, sp, compare);
SPLAY_GENERATE(evase, element, sp, compare);

/* hauteur noire du sous-arbre, ou -1 si une regle est violee */
static int noirs(struct element *e, struct element *pere)
{
    if (!e) return 0;
    struct element *g = RB_LEFT(e, rb), *d = RB_RIGHT(e, rb);
    int rouge = RB_COLOR(e, rb) == RB_RED;
    if (RB_PARENT(e, rb) != pere || (rouge && (!pere || RB_COLOR(pere, rb) == RB_RED))) return -1;
    if ((g && compare(g, e) >= 0) || (d && compare(d, e) <= 0)) return -1;
    int a = noirs(g, e), b = noirs(d, e);
    return a < 0 || a != b ? -1 : a + !rouge;
}

#define NB 257
static void essais_arbres(void)
{
    static struct element e[NB];
    static char present[NB];
    struct rouges r = RB_INITIALIZER(r);
    struct evase s = SPLAY_INITIALIZER(s);
    struct element *x, *apres, cle;
    v("arbres : vides", RB_EMPTY(&r) && SPLAY_EMPTY(&s) && !RB_MIN(rouges, &r) && !SPLAY_MIN(evase, &s)
      && !SPLAY_FIND(evase, &s, &e[0]));
    for (int i = 0; i < NB; i++) e[i].cle = 2 * i;
    int ok_rb = 1, ok_sp = 1, nombre = 0;
    unsigned h = 1;
    /* insertions et retraits au hasard, les regles verifiees a chaque pas */
    for (int pas = 0; pas < 4000; pas++) {
        h = h * 1103515245 + 12345;
        int i = (h >> 16) % NB;
        if (!present[i]) {
            ok_rb = ok_rb && !RB_INSERT(rouges, &r, &e[i]);
            ok_sp = ok_sp && !SPLAY_INSERT(evase, &s, &e[i]);
            nombre++;
        } else {
            ok_rb = ok_rb && RB_REMOVE(rouges, &r, &e[i]) == &e[i];
            ok_sp = ok_sp && SPLAY_REMOVE(evase, &s, &e[i]) == &e[i];
            nombre--;
        }
        present[i] ^= 1;
        ok_rb = ok_rb && noirs(RB_ROOT(&r), NULL) >= 0;
    }
    v("RB : regles apres 4000 operations", ok_rb);
    v("SPLAY : insertions et retraits", ok_sp);
    int i = 0, n = 0;
    ok_rb = 1;
    RB_FOREACH(x, rouges, &r) { while (i < NB && !present[i]) i++; ok_rb = ok_rb && x == &e[i++]; n++; }
    v("RB : parcours", ok_rb && n == nombre);
    i = 0, n = 0, ok_sp = 1;
    SPLAY_FOREACH(x, evase, &s) { while (i < NB && !present[i]) i++; ok_sp = ok_sp && x == &e[i++]; n++; }
    v("SPLAY : parcours", ok_sp && n == nombre);
    n = 0, ok_rb = 1;
    int avant = 2 * NB;
    RB_FOREACH_REVERSE(x, rouges, &r) { ok_rb = ok_rb && x->cle < avant; avant = x->cle; n++; }
    v("RB : a rebours", ok_rb && n == nombre);
    ok_rb = ok_sp = 1;
    for (i = 0; i < NB; i++) {
        cle.cle = 2 * i;
        ok_rb = ok_rb && RB_FIND(rouges, &r, &cle) == (present[i] ? &e[i] : NULL);
        ok_sp = ok_sp && SPLAY_FIND(evase, &s, &cle) == (present[i] ? &e[i] : NULL);
        int j = i + 1;
        while (j < NB && !present[j]) j++;
        cle.cle = 2 * i + 1;
        ok_rb = ok_rb && RB_NFIND(rouges, &r, &cle) == (j < NB ? &e[j] : NULL) && !RB_FIND(rouges, &r, &cle);
    }
    v("RB : FIND et NFIND", ok_rb);
    v("SPLAY : FIND", ok_sp);
    x = RB_MIN(rouges, &r);
    struct element double_ = { .cle = x->cle };
    v("arbres : cle deja presente", RB_INSERT(rouges, &r, &double_) == x
      && SPLAY_INSERT(evase, &s, &double_) == x && SPLAY_MIN(evase, &s) == x);
    v("arbres : extremes", RB_MAX(rouges, &r) == SPLAY_MAX(evase, &s) && !RB_PREV(rouges, &r, x));
    ok_rb = 1;
    RB_FOREACH_SAFE(x, rouges, &r, apres) {
        RB_REMOVE(rouges, &r, x);
        SPLAY_REMOVE(evase, &s, x);
        ok_rb = ok_rb && noirs(RB_ROOT(&r), NULL) >= 0;
    }
    v("arbres : vides par le parcours", ok_rb && RB_EMPTY(&r) && SPLAY_EMPTY(&s));
}

/* chroot : rien au dehors ne reste atteignable, meme par ce qui etait ouvert avant ; a lancer par root */
static void essais_chroot(void)
{
    mkdir("/tmp/prison", 0755); mkdir("/tmp/prison/dedans", 0755); mkdir("/tmp/dehors.d", 0755);
    int d = open("/tmp/dehors.d", O_RDONLY), t = open("/tmp/dehors.d/temoin", O_WRONLY | O_CREAT, 0644);
    close(t);
    pid_t fils = fork();
    if (!fils) {
        char c[64];
        struct stat s, r;
        chdir("/tmp/dehors.d");
        v("chroot : appel", !chroot("/tmp/prison"));
        v("chroot : dossier courant ramene", getcwd(c, sizeof c) && !strcmp(c, "/"));
        v("chroot : .. ne sort pas", !stat("/../../..", &s) && !stat("/", &r) && s.st_ino == r.st_ino);
        v("chroot : chemin du dehors", stat("/tmp/dehors.d/temoin", &s) && errno == ENOENT);
        symlink("/../../tmp/dehors.d", "/lien");
        v("chroot : lien absolu", stat("/lien/temoin", &s) && errno == ENOENT);
        symlink("../../../tmp/dehors.d", "/dedans/lien");
        v("chroot : lien relatif", stat("/dedans/lien/temoin", &s) && errno == ENOENT);
        v("chroot : openat d'avant", openat(d, "temoin", O_RDONLY) < 0 && errno == EPERM);
        v("chroot : fchdir d'avant", fchdir(d) && errno == EPERM);
        v("chroot : getcwd dedans", !chdir("dedans") && getcwd(c, sizeof c) && !strcmp(c, "/dedans"));
        v("chroot : sans root", !setuid(1000) && chroot("/dedans") && errno == EPERM);
        v("reboot : sans root", reboot(RB_AUTOBOOT) && errno == EPERM);
        printf("chroot : %d/%d\n", bons, total);
        fflush(stdout);
        _exit(bons != total);
    }
    int e = 1;
    waitpid(fils, &e, 0);
    v("chroot : fils", WIFEXITED(e) && !WEXITSTATUS(e));
    v("reboot : demande inconnue", reboot(1234) && errno == EINVAL);
    unlink("/tmp/prison/lien"); unlink("/tmp/prison/dedans/lien"); rmdir("/tmp/prison/dedans"); rmdir("/tmp/prison");
    unlink("/tmp/dehors.d/temoin"); rmdir("/tmp/dehors.d");
    close(d);
}

static void essais_gsync(void)
{
    mach_port_t moi = mach_task_self();
    static unsigned int mot[2];
    unsigned int *m = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    int etat = 0;
    errno = 0;
    mot[0] = 5, mot[1] = 6;
    v("gsync : valeur differente", gsync_wait(moi, mot, 4, 0, 0, 0) == KERN_INVALID_ARGUMENT);
    v("gsync : second mot different", gsync_wait(moi, mot, 5, 7, 0, GSYNC_QUAD) == KERN_INVALID_ARGUMENT);
    v("gsync : delai nul", gsync_wait(moi, mot, 5, 0, 0, GSYNC_TIMED) == KERN_TIMEDOUT);
    v("gsync : delai", gsync_wait(moi, mot, 5, 6, 30, GSYNC_TIMED | GSYNC_QUAD) == KERN_TIMEDOUT);
    v("gsync : personne a reveiller", gsync_wake(moi, mot, 0, 0) == KERN_INVALID_ARGUMENT);
    v("gsync : mutation", gsync_wake(moi, mot, 9, GSYNC_MUTATE) == KERN_INVALID_ARGUMENT && mot[0] == 9);
    v("gsync : adresse", gsync_wait(moi, (unsigned int *)16, 0, 0, 0, 0) == KERN_INVALID_ADDRESS
      && gsync_wait(moi, (unsigned int *)((char *)mot + 1), 0, 0, 0, 0) == KERN_INVALID_ADDRESS);
    v("gsync : tache inconnue", gsync_wake(2, mot, 0, 0) == KERN_INVALID_ARGUMENT);

    /* deux fils d'un autre processus, reveilles par la memoire partagee */
    fflush(stdout);
    pid_t fils[2];
    m[0] = 0, m[1] = 0;
    for (int i = 0; i < 2; i++) {
        fils[i] = fork();
        if (!fils[i]) {
            __atomic_add_fetch(&m[1], 1, __ATOMIC_SEQ_CST);
            _exit(gsync_wait(moi, m, 0, 0, 5000, GSYNC_SHARED | GSYNC_TIMED) != KERN_SUCCESS);
        }
    }
    while (__atomic_load_n(&m[1], __ATOMIC_SEQ_CST) < 2) usleep(10000);
    usleep(100000);
    /* les deux attentes passent sur m + 2, la plus ancienne est reveillee */
    v("gsync : deplacement", gsync_requeue(moi, m, m + 2, 1, GSYNC_SHARED) == KERN_SUCCESS);
    v("gsync : plus rien a l'ancienne adresse", gsync_wake(moi, m, 0, GSYNC_SHARED | GSYNC_BROADCAST) == KERN_INVALID_ARGUMENT);
    v("gsync : reveil a la nouvelle", gsync_wake(moi, m + 2, 0, GSYNC_SHARED | GSYNC_BROADCAST) == KERN_SUCCESS);
    int bons_fils = 0;
    for (int i = 0; i < 2; i++) bons_fils += waitpid(fils[i], &etat, 0) == fils[i] && WIFEXITED(etat) && !WEXITSTATUS(etat);
    v("gsync : les deux fils reveilles", bons_fils == 2);
    munmap(m, 4096);
}

static void essais_horloges(void)
{
    clock_serv_t c = 0, d = 0;
    mach_timespec_t a, b, r;
    struct mach_timebase_info base;
    errno = 0;
    v("horloge : services", host_get_clock_service(mach_host_self(), SYSTEM_CLOCK, &c) == KERN_SUCCESS
      && host_get_clock_service(mach_host_self(), CALENDAR_CLOCK, &d) == KERN_SUCCESS && c != d
      && host_get_clock_service(mach_host_self(), 9, &c) == KERN_INVALID_ARGUMENT);
    v("horloge : calendrier", clock_get_time(d, &a) == KERN_SUCCESS && (time_t)a.tv_sec - time(NULL) >= -1 && (time_t)a.tv_sec - time(NULL) <= 1);
    v("horloge : base de temps", mach_timebase_info(&base) == KERN_SUCCESS && base.numer == 1 && base.denom == 1);
    unsigned long t0 = mach_absolute_time();
    v("horloge : attente jusqu'a une echeance", mach_wait_until(t0 + 100000000UL) == KERN_SUCCESS
      && mach_absolute_time() - t0 >= 100000000UL && mach_absolute_time() - t0 < 1000000000UL);
    v("horloge : echeance passee", mach_wait_until(1) == KERN_SUCCESS);
    clock_get_time(c, &a);
    v("horloge : clock_sleep relatif", clock_sleep(c, TIME_RELATIVE, (mach_timespec_t){ 0, 50000000 }, &b) == KERN_SUCCESS
      && (b.tv_sec - a.tv_sec) * NSEC_PER_SEC + b.tv_nsec - a.tv_nsec >= 50000000UL);
    v("horloge : clock_sleep absolu", clock_sleep(d, TIME_ABSOLUTE, (mach_timespec_t){ 1, 0 }, &r) == KERN_SUCCESS && r.tv_sec > 1);
    v("horloge : temps incorrect", clock_sleep(c, TIME_RELATIVE, (mach_timespec_t){ 0, -1 }, NULL) == KERN_INVALID_ARGUMENT
      && clock_get_time(77, &a) == KERN_INVALID_ARGUMENT && errno == 0);
}

static void *attend_semaphore(void *arg) { return (void *)(long)semaphore_wait(*(semaphore_t *)arg); }

static void essais_semaphores(void)
{
    mach_port_t moi = mach_task_self();
    static semaphore_t s, t;
    pthread_t f[2];
    void *r0, *r1;
    errno = 0;
    v("semaphore : creation", semaphore_create(moi, &s, SYNC_POLICY_FIFO, 1) == KERN_SUCCESS && s
      && semaphore_create(moi, &t, SYNC_POLICY_FIFO, -1) == KERN_INVALID_ARGUMENT
      && semaphore_create(moi, &t, SYNC_POLICY_FIFO, 0) == KERN_SUCCESS && s != t);
    v("semaphore : pris sans attendre", semaphore_wait(s) == KERN_SUCCESS);
    v("semaphore : delai nul", semaphore_timedwait(s, (mach_timespec_t){ 0, 0 }) == KERN_OPERATION_TIMED_OUT);
    v("semaphore : delai", semaphore_timedwait(s, (mach_timespec_t){ 0, 40000000 }) == KERN_OPERATION_TIMED_OUT);
    v("semaphore : signal garde", semaphore_signal(s) == KERN_SUCCESS && semaphore_wait(s) == KERN_SUCCESS);
    pthread_create(&f[0], NULL, attend_semaphore, &s);
    pthread_create(&f[1], NULL, attend_semaphore, &s);
    usleep(100000);
    struct mach_objet o;
    int vu = 0;
    for (int i = 0; mach_port_space_next(&i, &o) == KERN_SUCCESS; )
        vu |= o.genre == OBJET_SEMAPHORE && o.nom == s && o.attentes == 2 && o.pid == getpid();
    v("semaphore : inventaire", vu);
    semaphore_signal_all(s);
    pthread_join(f[0], &r0); pthread_join(f[1], &r1);
    v("semaphore : tous reveilles", (long)r0 == KERN_SUCCESS && (long)r1 == KERN_SUCCESS);
    v("semaphore : signal_all ne compte pas", semaphore_timedwait(s, (mach_timespec_t){ 0, 0 }) == KERN_OPERATION_TIMED_OUT);
    fflush(stdout);
    pid_t fils = fork();
    int etat = 0;
    if (!fils) _exit(semaphore_wait_signal(s, t) != KERN_SUCCESS);
    v("semaphore : wait_signal signale", semaphore_wait(t) == KERN_SUCCESS);
    semaphore_signal(s);
    v("semaphore : entre processus", waitpid(fils, &etat, 0) == fils && WIFEXITED(etat) && !WEXITSTATUS(etat));
    pthread_create(&f[0], NULL, attend_semaphore, &s);
    usleep(100000);
    v("semaphore : destruction", semaphore_destroy(moi, s) == KERN_SUCCESS);
    pthread_join(f[0], &r0);
    v("semaphore : attente terminee", (long)r0 == KERN_TERMINATED);
    v("semaphore : nom perime", semaphore_signal(s) == KERN_INVALID_ARGUMENT);
    fils = fork();
    if (!fils) _exit(!(!setuid(1000) && semaphore_signal(t) == KERN_INVALID_RIGHT));
    v("semaphore : autre utilisateur refuse", waitpid(fils, &etat, 0) == fils && WIFEXITED(etat) && !WEXITSTATUS(etat));
    /* le semaphore disparait avec son createur */
    int p[2];
    semaphore_t u = 0;
    if (!pipe(p)) {
        fils = fork();
        if (!fils) { semaphore_create(moi, &u, SYNC_POLICY_FIFO, 0); _exit(write(p[1], &u, sizeof u) != sizeof u); }
        v("semaphore : fin du createur", read(p[0], &u, sizeof u) == sizeof u && waitpid(fils, &etat, 0) == fils
          && u && semaphore_signal(u) == KERN_INVALID_ARGUMENT);
        close(p[0]); close(p[1]);
    }
    v("semaphore : errno intact", semaphore_destroy(moi, t) == KERN_SUCCESS && errno == 0);
}

static void essais_taches(void)
{
    mach_port_t moi = mach_task_self();
    struct task_basic_info b;
    struct thread_basic_info f;
    mach_msg_type_number_t n = TASK_BASIC_INFO_COUNT, nb = 0;
    thread_t *fils = NULL;
    task_t t = 0;
    int pid = 0;
    errno = 0;
    v("tache : info", task_info(moi, TASK_BASIC_INFO, (task_info_t)&b, &n) == KERN_SUCCESS && b.thread_count == 1
      && b.resident_size > 0 && b.resident_size <= b.virtual_size && !b.suspend_count);
    v("tache : par pid", task_for_pid(moi, getpid(), &t) == KERN_SUCCESS && pid_for_task(t, &pid) == KERN_SUCCESS && pid == getpid());
    v("tache : absente", task_for_pid(moi, 30000, &t) == KERN_INVALID_ARGUMENT);
    n = 1;
    v("tache : tampon trop court", task_info(moi, TASK_BASIC_INFO, (task_info_t)&b, &n) == KERN_INVALID_ARGUMENT);
    n = THREAD_BASIC_INFO_COUNT;
    v("tache : ses fils", task_threads(moi, &fils, &nb) == KERN_SUCCESS && nb == 1 && fils[0] == mach_thread_self()
      && thread_info(fils[0], THREAD_BASIC_INFO, (thread_info_t)&f, &n) == KERN_SUCCESS
      && f.thread_id == syscall(SYS_gettid, 0, 0, 0) && f.run_state == TH_STATE_RUNNING);
    v("tache : liste rendue", vm_deallocate(moi, (vm_address_t)fils, nb * sizeof *fils) == KERN_SUCCESS);

    vm_address_t a = 0;
    mach_vm_address_t r;
    mach_vm_size_t taille;
    struct vm_region_basic_info g;
    mach_port_t objet;
    vm_size_t page = 0;
    v("vm : page", host_page_size(mach_host_self(), &page) == KERN_SUCCESS && page == 4096);
    v("vm : allocation", vm_allocate(moi, &a, 3 * 4096, VM_FLAGS_ANYWHERE) == KERN_SUCCESS && a && !*(char *)a);
    vm_address_t deja = a;
    v("vm : place prise", vm_allocate(moi, &deja, 4096, VM_FLAGS_FIXED) == KERN_NO_SPACE);
    v("vm : protection", vm_protect(moi, a, 3 * 4096, 0, VM_PROT_READ) == KERN_SUCCESS);
    r = a;
    n = VM_REGION_BASIC_INFO_COUNT;
    v("vm : region", mach_vm_region(moi, &r, &taille, VM_REGION_BASIC_INFO, (vm_region_info_t)&g, &n, &objet) == KERN_SUCCESS
      && r == a && taille == 3 * 4096 && g.genre == VM_GENRE_PROJECTION && g.protection == VM_PROT_READ && g.resident_pages == 3);
    r = 0;
    int genres = 0, ordre = 1;
    mach_vm_address_t avant = 0;
    for (;;) {
        n = VM_REGION_BASIC_INFO_COUNT;
        if (mach_vm_region(moi, &r, &taille, VM_REGION_BASIC_INFO, (vm_region_info_t)&g, &n, &objet) != KERN_SUCCESS) break;
        ordre &= r >= avant && taille > 0;
        genres |= 1 << g.genre;
        avant = r += taille;
    }
    v("vm : programme, projection et pile, en ordre", ordre && (genres & (1 << VM_GENRE_PROGRAMME))
      && (genres & (1 << VM_GENRE_PROJECTION)) && (genres & (1 << VM_GENRE_PILE)));
    v("vm : rendue", vm_deallocate(moi, a, 3 * 4096) == KERN_SUCCESS);
    fflush(stdout);
    pid_t p = fork();
    int etat = 0;
    if (!p) _exit(!(!setuid(1000) && task_for_pid(moi, getppid(), &t) == KERN_FAILURE));
    v("tache : autre utilisateur refuse", waitpid(p, &etat, 0) == p && WIFEXITED(etat) && !WEXITSTATUS(etat));
    v("tache : errno intact", errno == 0);
}

static void essais_sysctl(void)
{
    int page = 0, mib[CTL_MAXNAME];
    unsigned long memoire = 0;
    char t[64];
    size_t n = sizeof page, m = CTL_MAXNAME;
    v("sysctl : entier", !sysctlbyname("hw.pagesize", &page, &n, 0, 0) && page == 4096 && n == sizeof page);
    n = sizeof memoire;
    v("sysctl : entier long", !sysctlbyname("hw.memsize", &memoire, &n, 0, 0) && memoire > 1UL << 24);
    n = sizeof t;
    v("sysctl : texte", !sysctlbyname("kern.ostype", t, &n, 0, 0) && !strcmp(t, "POSIX-NOYAU") && n == 12);
    n = 0;
    v("sysctl : taille demandee", !sysctlbyname("kern.ostype", 0, &n, 0, 0) && n == 12);
    n = 3;
    v("sysctl : place insuffisante", sysctlbyname("kern.ostype", t, &n, 0, 0) == -1 && errno == ENOMEM);
    n = sizeof t;
    v("sysctl : noms ajoutes", !sysctlbyname("machdep.cpu.vendor", t, &n, 0, 0) && strlen(t) == 12);
    v("sysctl : nom inconnu", sysctlbyname("kern.rien", t, &n, 0, 0) == -1 && errno == ENOENT);
    v("sysctl : lecture seule", sysctlbyname("kern.hz", 0, 0, "1", 1) == -1 && errno == EPERM);
    n = sizeof page;
    v("sysctl : par numeros", !sysctlnametomib("hw.pagesize", mib, &m) && m == 2 && mib[0] == CTL_HW && mib[1] == HW_PAGESIZE
      && !sysctl(mib, 2, &page, &n, 0, 0) && page == 4096);
}

/* ---------- sys/gnu/linux ---------- */
static int fini(pid_t p) { int e = 0; return waitpid(p, &e, 0) == p && WIFEXITED(e) && !WEXITSTATUS(e); }

static void essais_evenements(void)
{
    eventfd_t c = 0;
    int e = eventfd(3, EFD_NONBLOCK);
    v("eventfd : creation", e >= 0);
    v("eventfd : lecture du depart", eventfd_read(e, &c) == 0 && c == 3);
    v("eventfd : vide", eventfd_read(e, &c) == -1 && errno == EAGAIN);
    v("eventfd : somme", !eventfd_write(e, 2) && !eventfd_write(e, 5) && !eventfd_read(e, &c) && c == 7);
    close(e);
    e = eventfd(2, EFD_SEMAPHORE | EFD_NONBLOCK);
    v("eventfd : semaphore", !eventfd_read(e, &c) && c == 1 && !eventfd_read(e, &c) && c == 1 && eventfd_read(e, &c) == -1);
    close(e);
    e = eventfd(0, 0);
    fflush(stdout);
    pid_t p = fork();
    if (!p) { usleep(50000); _exit(eventfd_write(e, 9) != 0); }
    v("eventfd : attente entre processus", !eventfd_read(e, &c) && c == 9 && fini(p));
    close(e);

    int t = timerfd_create(1, TFD_NONBLOCK);
    struct itimerspec d = { { 0, 0 }, { 0, 50000000 } }, r;
    unsigned long n = 0;
    v("timerfd : creation", t >= 0 && read(t, &n, 8) == -1 && errno == EAGAIN);
    v("timerfd : armement", !timerfd_settime(t, 0, &d, NULL) && !timerfd_gettime(t, &r) && r.it_value.tv_nsec > 0);
    struct pollfd pf = { t, POLLIN, 0 };
    v("timerfd : poll", poll(&pf, 1, 1000) == 1 && read(t, &n, 8) == 8 && n == 1);
    d.it_interval.tv_nsec = 20000000; d.it_value.tv_nsec = 20000000;
    timerfd_settime(t, 0, &d, NULL);
    usleep(110000);
    v("timerfd : echeances comptees", read(t, &n, 8) == 8 && n >= 4);
    v("timerfd : ancienne valeur", !timerfd_settime(t, 0, &(struct itimerspec){ { 0, 0 }, { 0, 0 } }, &r) && r.it_interval.tv_nsec == 20000000);
    close(t);

    sigset_t m, avant;
    sigemptyset(&m); sigaddset(&m, SIGUSR1);
    sigprocmask(SIG_BLOCK, &m, &avant);
    int sf = signalfd(-1, &m, SFD_NONBLOCK);
    struct signalfd_siginfo si;
    v("signalfd : rien", sf >= 0 && read(sf, &si, sizeof si) == -1 && errno == EAGAIN);
    kill(getpid(), SIGUSR1);
    v("signalfd : le signal est lu", read(sf, &si, sizeof si) == sizeof si && si.ssi_signo == SIGUSR1 && si.ssi_pid == (unsigned)getpid());
    v("signalfd : consomme", read(sf, &si, sizeof si) == -1);
    close(sf);
    sigprocmask(SIG_SETMASK, &avant, NULL);

    mkdir("/tmp/in", 0755);
    int in = inotify_init1(IN_NONBLOCK), w = inotify_add_watch(in, "/tmp/in", IN_ALL_EVENTS);
    static unsigned long tampon[64];
    struct inotify_event *ev = (struct inotify_event *)tampon;
    v("inotify : surveillance", in >= 0 && w == 1);
    int fd = open("/tmp/in/a", O_CREAT | O_WRONLY, 0644);
    v("inotify : creation vue", read(in, tampon, sizeof tampon) > 0 && ev->wd == w && ev->mask == IN_CREATE && !strcmp(ev->name, "a"));
    write(fd, "x", 1); close(fd);
    v("inotify : ecriture vue", read(in, tampon, sizeof tampon) > 0 && ev->mask == IN_MODIFY && !strcmp(ev->name, "a"));
    unlink("/tmp/in/a");
    v("inotify : suppression vue", read(in, tampon, sizeof tampon) > 0 && ev->mask == IN_DELETE);
    rmdir("/tmp/in");
    int vus = 0;
    ssize_t l = read(in, tampon, sizeof tampon);
    for (char *q = (char *)tampon; q < (char *)tampon + l; q += sizeof *ev + ((struct inotify_event *)q)->len) vus |= ((struct inotify_event *)q)->mask;
    v("inotify : dossier supprime", (vus & IN_DELETE_SELF) && (vus & IN_IGNORED) && inotify_rm_watch(in, w) == -1);
    close(in);
}

static void essais_epoll(void)
{
    int tube[2], ep = epoll_create1(0);
    struct epoll_event e = { EPOLLIN, { .u32 = 42 } }, r[4];
    pipe(tube);
    v("epoll : creation", ep >= 0);
    v("epoll : ajout", !epoll_ctl(ep, EPOLL_CTL_ADD, tube[0], &e) && epoll_ctl(ep, EPOLL_CTL_ADD, tube[0], &e) == -1 && errno == EEXIST);
    v("epoll : rien de pret", epoll_wait(ep, r, 4, 20) == 0);
    write(tube[1], "a", 1);
    v("epoll : pret", epoll_wait(ep, r, 4, -1) == 1 && r[0].events == EPOLLIN && r[0].data.u32 == 42);
    v("epoll : reste pret", epoll_wait(ep, r, 4, 0) == 1);
    e.events = EPOLLIN | EPOLLONESHOT;
    v("epoll : une seule fois", !epoll_ctl(ep, EPOLL_CTL_MOD, tube[0], &e) && epoll_wait(ep, r, 4, 0) == 1 && epoll_wait(ep, r, 4, 0) == 0);
    v("epoll : retrait", !epoll_ctl(ep, EPOLL_CTL_DEL, tube[0], NULL) && epoll_ctl(ep, EPOLL_CTL_DEL, tube[0], NULL) == -1 && errno == ENOENT);
    int f = open("/etc/motd", O_RDONLY);
    v("epoll : fichier ordinaire refuse", epoll_ctl(ep, EPOLL_CTL_ADD, f, &e) == -1 && errno == EPERM);
    close(f);
    e.events = EPOLLIN;
    epoll_ctl(ep, EPOLL_CTL_ADD, tube[0], &e);
    close(tube[0]);
    v("epoll : fermeture retire", epoll_wait(ep, r, 4, 0) == 0);
    close(tube[1]); close(ep);
}

static void essais_memoire_linux(void)
{
    int fd = memfd_create("essai", MFD_CLOEXEC);
    char t[8] = "";
    struct stat s;
    v("memfd : ecriture et relecture", fd >= 0 && write(fd, "abc", 3) == 3 && pread(fd, t, 3, 0) == 3 && !memcmp(t, "abc", 3));
    v("memfd : sans nom", !fstat(fd, &s) && s.st_nlink == 0 && s.st_size == 3 && (fcntl(fd, F_GETFD) & FD_CLOEXEC));
    close(fd);
    char *m = mmap(NULL, 8192, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    unsigned char la[4] = { 0 };
    m[0] = 'z'; m[4096] = 'y';
    v("mincore", !mincore(m, 8192, la) && la[0] == 1 && la[1] == 1);
    char *g = mremap(m, 8192, 16384, MREMAP_MAYMOVE);
    v("mremap : agrandit", g != MAP_FAILED && g[0] == 'z' && g[4096] == 'y' && g[16383] == 0);
    /* une projection juste apres oblige a deplacer */
    void *gene = mmap(g + 16384, 4096, PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    v("mremap : sur place refuse", gene == g + 16384 && mremap(g, 16384, 32768, 0) == MAP_FAILED && errno == ENOMEM);
    char *h2 = mremap(g, 16384, 32768, MREMAP_MAYMOVE);
    v("mremap : deplace", h2 != MAP_FAILED && h2 != g && h2[0] == 'z' && h2[4096] == 'y');
    v("mremap : retrecit", mremap(h2, 32768, 4096, 0) == h2 && h2[0] == 'z' && mincore(h2 + 4096, 4096, la) == -1);
    v("madvise : remet a zero", !madvise(h2, 4096, MADV_DONTNEED) && h2[0] == 0);
    munmap(h2, 4096); munmap(gene, 4096);
}

static void essais_fichiers_linux(void)
{
    int a = open("/tmp/lx", O_CREAT | O_TRUNC | O_RDWR, 0644), b = open("/tmp/lx", O_RDWR);
    v("flock : exclusif", !flock(a, LOCK_EX) && flock(b, LOCK_EX | LOCK_NB) == -1 && errno == EWOULDBLOCK);
    v("flock : partage", !flock(a, LOCK_SH) && !flock(b, LOCK_SH | LOCK_NB));
    v("flock : rendu", !flock(a, LOCK_UN) && !flock(b, LOCK_EX | LOCK_NB));
    fflush(stdout);
    pid_t p = fork();
    if (!p) { close(b); _exit(flock(a, LOCK_EX) != 0); }
    usleep(50000);
    close(b);
    v("flock : rendu a la fermeture", fini(p));
    write(a, "0123456789", 10);
    int c = open("/tmp/lx2", O_CREAT | O_TRUNC | O_RDWR, 0644);
    off_t de = 2, vers = 0;
    char t[16] = "";
    v("copy_file_range", copy_file_range(a, &de, c, &vers, 5, 0) == 5 && de == 7 && vers == 5 && pread(c, t, 5, 0) == 5 && !memcmp(t, "23456", 5));
    int tube[2];
    pipe(tube);
    de = 6;
    v("sendfile", sendfile(tube[1], a, &de, 100) == 4 && de == 10 && read(tube[0], t, 16) == 4 && !memcmp(t, "6789", 4));
    char x[3] = "", y[3] = "";
    struct iovec io[2] = { { x, 3 }, { y, 3 } };
    v("preadv", preadv(a, io, 2, 1) == 6 && !memcmp(x, "123", 3) && !memcmp(y, "456", 3));
    v("pwritev", pwritev(c, io, 2, 0) == 6 && pread(c, t, 6, 0) == 6 && !memcmp(t, "123456", 6));
    v("close_range", !close_range(tube[0], tube[1], 0) && fcntl(tube[0], F_GETFD) == -1 && fcntl(tube[1], F_GETFD) == -1);
    close(c);

    char val[32] = "", noms[64];
    v("xattr : pose", !setxattr("/tmp/lx", "user.un", "bleu", 4, XATTR_CREATE));
    v("xattr : deja la", setxattr("/tmp/lx", "user.un", "x", 1, XATTR_CREATE) == -1 && errno == EEXIST);
    v("xattr : absent", getxattr("/tmp/lx", "user.deux", val, sizeof val) == -1 && errno == ENODATA);
    v("xattr : lecture", getxattr("/tmp/lx", "user.un", NULL, 0) == 4 && fgetxattr(a, "user.un", val, sizeof val) == 4 && !memcmp(val, "bleu", 4));
    v("xattr : tampon trop petit", getxattr("/tmp/lx", "user.un", val, 2) == -1 && errno == ERANGE);
    v("xattr : liste", !fsetxattr(a, "user.deux", "", 0, 0) && listxattr("/tmp/lx", noms, sizeof noms) == 18);
    v("xattr : autre espace", setxattr("/tmp/lx", "trusted.x", "1", 1, 0) == -1 && errno == ENOTSUP);
    v("xattr : retrait", !removexattr("/tmp/lx", "user.un") && removexattr("/tmp/lx", "user.un") == -1 && errno == ENODATA);
    close(a); unlink("/tmp/lx"); unlink("/tmp/lx2");
    a = open("/tmp/lx", O_CREAT | O_RDWR, 0644);
    v("xattr : parti avec le fichier", listxattr("/tmp/lx", noms, sizeof noms) == 0);
    close(a); unlink("/tmp/lx");
}

static void essais_divers_linux(void)
{
    char nom[16] = "";
    int s = 0;
    v("prctl : nom", !prctl(PR_SET_NAME, "essai-linux-trop-long") && !prctl(PR_GET_NAME, nom) && !strcmp(nom, "essai-linux-tro"));
    v("prctl : signal du pere", !prctl(PR_SET_PDEATHSIG, SIGTERM) && !prctl(PR_GET_PDEATHSIG, &s) && s == SIGTERM && !prctl(PR_SET_PDEATHSIG, 0));
    int tube[2];
    pipe(tube);
    fflush(stdout);
    pid_t p = fork();
    if (!p) {
        if (!fork()) {                      /* le petit-fils attend la mort de son pere */
            sigset_t m;
            int recu = 0;
            char o = 'n';
            sigemptyset(&m); sigaddset(&m, SIGUSR2);
            sigprocmask(SIG_BLOCK, &m, NULL);
            prctl(PR_SET_PDEATHSIG, SIGUSR2);
            write(tube[1], "p", 1);
            if (!sigwait(&m, &recu) && recu == SIGUSR2) o = 'o';
            write(tube[1], &o, 1);
            _exit(0);
        }
        usleep(100000);
        _exit(0);
    }
    char o[2] = "";
    v("prctl : le fils est prevenu", read(tube[0], o, 1) == 1 && fini(p) && read(tube[0], o + 1, 1) == 1 && o[1] == 'o');
    close(tube[0]); close(tube[1]);

    struct sysinfo si;
    v("sysinfo", !sysinfo(&si) && si.totalram > si.freeram && si.freeram > 0 && si.procs > 0 && si.mem_unit == 1);
    char ancien[32], dom[32];
    gethostname(ancien, sizeof ancien);
    v("sethostname", !sethostname("lx", 2) && !gethostname(dom, sizeof dom) && !strcmp(dom, "lx"));
    sethostname(ancien, strlen(ancien));
    v("setdomainname", !setdomainname("essai", 5) && !getdomainname(dom, sizeof dom) && !strcmp(dom, "essai"));
    setdomainname("", 0);
    struct timeval tv;
    gettimeofday(&tv, NULL);
    v("settimeofday", !settimeofday(&tv, NULL));

    int paire[2];
    socketpair(AF_UNIX, SOCK_DGRAM, 0, paire);
    char r1[8], r2[8];
    struct iovec es[2] = { { "un", 2 }, { "deux", 4 } }, lu[2] = { { r1, 8 }, { r2, 8 } };
    struct mmsghdr env[2], rec[2];
    memset(env, 0, sizeof env); memset(rec, 0, sizeof rec);
    for (int i = 0; i < 2; i++) {
        env[i].msg_hdr.msg_iov = &es[i]; env[i].msg_hdr.msg_iovlen = 1;
        rec[i].msg_hdr.msg_iov = &lu[i]; rec[i].msg_hdr.msg_iovlen = 1;
    }
    v("sendmmsg", sendmmsg(paire[0], env, 2, 0) == 2 && env[0].msg_len == 2 && env[1].msg_len == 4);
    v("recvmmsg", recvmmsg(paire[1], rec, 2, MSG_WAITFORONE, NULL) == 2 && rec[0].msg_len == 2 && rec[1].msg_len == 4 && !memcmp(r2, "deux", 4));
    close(paire[0]); close(paire[1]);

    int sem = semget(IPC_PRIVATE, 1, 0600);
    struct sembuf prend = { 0, -1, 0 }, rend = { 0, 1, 0 };
    struct timespec bref = { 0, 30000000 };
    v("semtimedop : delai", semtimedop(sem, &prend, 1, &bref) == -1 && errno == EAGAIN);
    v("semtimedop : pris", !semop(sem, &rend, 1) && !semtimedop(sem, &prend, 1, &bref));
    semctl(sem, 0, IPC_RMID);
}

static volatile unsigned long puits;
static void essais_pc_sample(void)
{
    static struct sampled_pc pcs[PC_SAMPLE_MAX];
    unsigned int usec = 0, seq = 0, n = PC_SAMPLE_MAX;
    errno = 0;
    v("pc : pas encore releve", task_get_sampled_pcs(0, &seq, pcs, &n) == KERN_FAILURE);
    v("pc : debut", task_enable_pc_sampling(0, &usec) == KERN_SUCCESS && usec > 0 && usec <= 100000);
    for (time_t fin = time(NULL) + 2; time(NULL) < fin; ) for (int i = 0; i < 100000; i++) puits += i;
    n = PC_SAMPLE_MAX;
    v("pc : releves", task_get_sampled_pcs(0, &seq, pcs, &n) == KERN_SUCCESS && n > 10 && seq == n);
    int dedans = 1;
    for (unsigned i = 0; i < n; i++) dedans &= pcs[i].pc >= 0x40000000UL && pcs[i].pc < 0x80000000UL && pcs[i].id > 0;
    v("pc : adresses du programme", n && dedans);
    unsigned int avant = seq;
    n = 1;
    for (time_t fin = time(NULL) + 2; time(NULL) < fin; ) puits++;
    v("pc : la suite seulement, bornee", task_get_sampled_pcs(0, &seq, pcs, &n) == KERN_SUCCESS && n == 1 && seq == avant + 1);
    v("pc : fin", task_disable_pc_sampling(0) == KERN_SUCCESS && task_disable_pc_sampling(0) == KERN_FAILURE);
    v("pc : processus inconnu", task_enable_pc_sampling(30000, NULL) == KERN_INVALID_ARGUMENT);
    fflush(stdout);
    pid_t fils = fork();
    int etat = 0;
    if (!fils) _exit(!(!setuid(1000) && task_enable_pc_sampling(getppid(), NULL) == KERN_INVALID_RIGHT));
    waitpid(fils, &etat, 0);
    v("pc : autre utilisateur refuse", WIFEXITED(etat) && !WEXITSTATUS(etat));
    v("pc : errno intact", errno == 0);
}

#include "essais_bsd.h"

int main(int ac, char **av)
{
    if (ac > 1 && !strcmp(av[1], "chroot")) {        /* seul : essai demandant root */
        essais_chroot();
        return bons != total;
    }
    essais_posix();
    codages();
    essais_json();
    essais_ini();
    essais_v7();
    essais_files();
    essais_chaines();
    essais_options();
    essais_err();
    essai_daemon();
    essais_kqueue();
    essai_charge();
    essais_mach();
    essais_gsync();
    essais_rfork();
    essais_descripteurs();
    essais_procctl();
    essais_ktrace();
    essais_umtx();
    essais_sysctl();
    essais_kinfo();
    essais_pc_sample();
    essais_horloges();
    essais_semaphores();
    essais_taches();
    essais_sysctl_bsd();
    essais_evenements();
    essais_epoll();
    essais_memoire_linux();
    essais_fichiers_linux();
    essais_divers_linux();
    essais_tailles();
    essais_fparseln();
    essais_pidfile();
    essais_pty();
    essais_sbuf();
    essais_md();
    essais_execinfo();
    essais_arbres();
    printf("bibliotheques : %d/%d\n", bons, total);
    return bons != total;
}
