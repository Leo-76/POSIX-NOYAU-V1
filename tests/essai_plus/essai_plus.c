/* essais des complements : en-tetes C11, conversions, bases, expansion de mots, flux larges */
#include <libc.h>
#include <posix.h>
#include <string.h>
#include <fcntl.h>
#include <signal.h>
#include <time.h>
#include <threads.h>
#include <stdatomic.h>
#include <uchar.h>
#include <endian.h>
#include <iconv.h>
#include <monetary.h>
#include <utmpx.h>
#include <ndbm.h>
#include <wordexp.h>
#include <wchar.h>
#include <spawn.h>
#include <semaphore.h>
#include <dirent.h>

static int essais, echecs;
#define V(c) do { essais++; if (!(c)) { echecs++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)

static mtx_t verrou;
static once_flag une = ONCE_FLAG_INIT;
static atomic_int total;
static int initialise;
static void init(void) { initialise++; }
static int travail(void *p)
{
    call_once(&une, init);
    for (int i = 0; i < 1000; i++) atomic_fetch_add(&total, 1);
    mtx_lock(&verrou); mtx_unlock(&verrou);
    return (int)(long)p * 2;
}
static int par_dizaine(const void *a, const void *b, void *p) { return (*(const int *)a - *(const int *)b) * *(int *)p; }

int main(void)
{
    /* threads.h, stdatomic.h */
    thrd_t t[3]; int r, somme = 0;
    V(mtx_init(&verrou, mtx_plain) == thrd_success);
    for (int i = 0; i < 3; i++) V(thrd_create(&t[i], travail, (void *)(long)(i + 1)) == thrd_success);
    for (int i = 0; i < 3; i++) { thrd_join(t[i], &r); somme += r; }
    V(somme == 12 && atomic_load(&total) == 3000 && initialise == 1);
    int attendu = 3000;
    V(atomic_compare_exchange_strong(&total, &attendu, 1) && atomic_load(&total) == 1);

    /* octets, nombres, chaines */
    V(htobe16(0x1234) == 0x3412 && be32toh(htobe32(7)) == 7 && le64toh(9) == 9);
    srand48(1); double x = drand48(); srand48(1); V(x == drand48() && x >= 0 && x < 1);
    srandom(5); long a = random(); srandom(5); V(a == random());
    V(a64l(l64a(123456)) == 123456);
    int tab[5] = { 3, 1, 5, 2, 4 }, sens = -1;
    qsort_r(tab, 5, sizeof *tab, par_dizaine, &sens);
    V(tab[0] == 5 && tab[4] == 1);
    V(memmem("abcdef", 6, "cd", 2) != NULL && ffsl(8) == 4);
    char s[32]; int n;
    V(!sig2str(SIGINT, s) && !strcmp(s, "INT") && !str2sig("TERM", &n) && n == SIGTERM);
    swab("abcd", s, 4); V(!memcmp(s, "badc", 4));
    char var[] = "ESSAI=oui"; V(!putenv(var) && !strcmp(getenv("ESSAI"), "oui"));
    void *m = aligned_alloc(64, 128); V(m && !((long)m & 63)); free(m);

    /* iconv, strfmon */
    iconv_t c = iconv_open("UTF-8", "ISO-8859-1");
    char ent[] = "\xe9t\xe9", sor[16], *pe = ent, *ps = sor; size_t ne = 3, ns = sizeof sor;
    V(c != (iconv_t)-1 && iconv(c, &pe, &ne, &ps, &ns) == 0 && ps - sor == 5 && !memcmp(sor, "\xc3\xa9t\xc3\xa9", 5));
    iconv_close(c);
    c = iconv_open("UTF-16LE", "UTF-8");
    char e2[] = "A\xff"; pe = e2; ps = sor; ne = 2; ns = sizeof sor;
    V(iconv(c, &pe, &ne, &ps, &ns) == (size_t)-1 && errno == EILSEQ && ne == 1 && sor[0] == 'A' && !sor[1]);
    iconv_close(c);
    V(strfmon(s, sizeof s, "[%n|%(8i]", 1234.5, -2.0) > 0 && !strcmp(s, "[1234.50|  (2.00)]"));

    /* wchar et uchar */
    wchar_t w[64];
    V(swprintf(w, 64, L"%d-%ls", 7, L"ab") == 4 && !wcscmp(w, L"7-ab"));
    int k = 0; wchar_t mot[16];
    V(swscanf(L"42 oui", L"%d %ls", &k, mot) == 2 && k == 42 && !wcscmp(mot, L"oui"));
    V(wcslcpy(w, L"abc", 3) == 3 && !wcscmp(w, L"ab") && wcslcat(w, L"cd", 64) == 4 && wcstoll(L"-12", NULL, 10) == -12);
    char32_t u; V(mbrtoc32(&u, "z", 1, NULL) == 1 && u == 'z');

    /* ndbm */
    DBM *d = dbm_open("/tmp/base", O_RDWR | O_CREAT, 0644);
    datum cle = { "nom", 3 }, val = { "valeur", 6 };
    V(d && !dbm_store(d, cle, val, DBM_INSERT) && dbm_store(d, cle, val, DBM_INSERT) == 1);
    dbm_close(d);
    d = dbm_open("/tmp/base", O_RDONLY, 0);
    datum lu = dbm_fetch(d, cle);
    V(lu.dsize == 6 && !memcmp(lu.dptr, "valeur", 6) && dbm_firstkey(d).dsize == 3 && !dbm_nextkey(d).dptr);
    dbm_close(d);

    /* utmpx */
    struct utmpx ux = { .ut_type = USER_PROCESS, .ut_pid = getpid(), .ut_line = "tty1", .ut_id = "t1", .ut_user = "essai" };
    if (!pututxline(&ux)) printf("pututxline : %s\n", strerror(errno));
    V(pututxline(&ux) != NULL);
    setutxent();
    struct utmpx *q = getutxline(&ux);
    V(q && !strcmp(q->ut_user, "essai"));
    endutxent();

    /* wordexp */
    wordexp_t we;
    V(!wordexp("un 'deux trois' $ESSAI $((2+3))", &we, 0) && we.we_wordc == 4 && !strcmp(we.we_wordv[1], "deux trois") && !strcmp(we.we_wordv[2], "oui") && !strcmp(we.we_wordv[3], "5"));
    wordfree(&we);
    V(wordexp("$(echo x)", &we, WRDE_NOCMD) == WRDE_CMDSUB && wordexp("a;b", &we, 0) == WRDE_BADCHAR);

    /* temps, attentes, spawn, dossiers */
    struct timespec ts;
    V(timespec_get(&ts, TIME_UTC) == TIME_UTC);
    sem_t sem; sem_init(&sem, 0, 0);
    clock_gettime(CLOCK_MONOTONIC, &ts);
    V(sem_clockwait(&sem, CLOCK_MONOTONIC, &ts) == -1 && errno == ETIMEDOUT);
    posix_spawn_file_actions_t act; pid_t fils; int st = 1;
    posix_spawn_file_actions_init(&act);
    posix_spawn_file_actions_addchdir(&act, "/tmp");
    char *av[] = { "sh", "-c", "test \"$(pwd)\" = /tmp", NULL };
    V(!posix_spawn(&fils, "/bin/sh", &act, NULL, av, environ) && waitpid(fils, &st, 0) == fils && !st);
    DIR *dir = opendir("/tmp");
    readdir(dir);
    long ou = telldir(dir);
    struct dirent *e1 = readdir(dir);
    char nom[64]; strlcpy(nom, e1 ? e1->d_name : "", sizeof nom);
    seekdir(dir, ou);
    e1 = readdir(dir);
    V(e1 && !strcmp(e1->d_name, nom));
    closedir(dir);

    printf("essai_plus : %d/%d\n", essais - echecs, essais);
    return echecs != 0;
}
