/* essais des bibliotheques libcodec, libjson, libini et libv7, et des ajouts
   de la libc venus de l'usage BSD, dans le noyau */
#include <libc.h>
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

int main(void)
{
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
    printf("bibliotheques : %d/%d\n", bons, total);
    return bons != total;
}
