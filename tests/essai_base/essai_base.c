/* essais des fonctions courantes : options, popen, chaines, nombres, dates, comptes */
#include <libc.h>
#include <posix.h>
#include <fcntl.h>
#include <wchar.h>
#include <locale.h>
#include <libintl.h>
#include <devctl.h>

static int fautes, nombre;
#define V(c) do { nombre++; if (!(c)) { printf("ECHEC essai_base ligne %d (errno %d)\n", __LINE__, errno); fautes++; } } while (0)

static void options(void)
{
    char *av[] = { "p", "-ab", "-cval", "-c", "autre", "-z", "-c", "--", 0 };
    optind = 1; opterr = 0;
    V(getopt(7, av, "abc:") == 'a' && getopt(7, av, "abc:") == 'b');
    V(getopt(7, av, "abc:") == 'c' && !strcmp(optarg, "val"));
    V(getopt(7, av, "abc:") == 'c' && !strcmp(optarg, "autre"));
    V(getopt(7, av, "abc:") == '?' && optopt == 'z');
    V(getopt(7, av, ":abc:") == ':' && optopt == 'c' && getopt(7, av, "abc:") == -1 && optind == 7);
    char *b[] = { "p", "-a", "--", "-b", 0 };
    optind = 1;
    V(getopt(4, b, "ab") == 'a' && getopt(4, b, "ab") == -1 && optind == 3);
    char *c[] = { "p", "-", "-a", 0 };
    optind = 1;
    V(getopt(3, c, "a") == -1 && optind == 1);
}
static void tuyaux(void)
{
    char l[64], m[64];
    FILE *f = popen("echo un; echo deux", "r"), *g = popen("cat >/tmp/popen.txt; exit 3", "w");
    V(f && g);
    V(fgets(l, sizeof l, f) && !strcmp(l, "un\n") && fgets(l, sizeof l, f) && !strcmp(l, "deux\n") && !fgets(l, sizeof l, f));
    V(pclose(f) == 0);
    V(fputs("vers le fils\n", g) >= 0);
    int st = pclose(g);
    V(WIFEXITED(st) && WEXITSTATUS(st) == 3);
    int d = open("/tmp/popen.txt", O_RDONLY);
    ssize_t n = read(d, m, sizeof m - 1);
    m[n > 0 ? n : 0] = 0; close(d); unlink("/tmp/popen.txt");
    V(!strcmp(m, "vers le fils\n"));
    V(!popen("true", "x") && errno == EINVAL && pclose(stdin) == -1);
}
static void descripteurs(void)
{
    int p[2];
    char b[8];
    struct stat st;
    V(pipe2(p, O_NONBLOCK | O_CLOEXEC) == 0 && read(p[0], b, 1) == -1 && errno == EAGAIN && fcntl(p[1], F_GETFD, 0) == FD_CLOEXEC);
    V(dup3(p[0], 20, O_CLOEXEC) == 20 && fcntl(20, F_GETFD, 0) == FD_CLOEXEC && dup3(p[0], 21, 0) == 21 && fcntl(21, F_GETFD, 0) == 0);
    V(dup3(p[0], p[0], 0) == -1 && errno == EINVAL);
    close(p[0]); close(p[1]); close(20); close(21);
    close(open("/tmp/tr", O_CREAT | O_WRONLY, 0644));
    V(truncate("/tmp/tr", 100) == 0 && stat("/tmp/tr", &st) == 0 && st.st_size == 100);
    V(truncate("/tmp/tr", 3) == 0 && stat("/tmp/tr", &st) == 0 && st.st_size == 3);
    V(truncate("/tmp", 0) == -1 && errno == EISDIR && truncate("/tmp/absent", 0) == -1 && errno == ENOENT);
    unlink("/tmp/tr");
    V(gethostname(b, sizeof b) == 0 && !strcmp(b, "noyau"));
}
static void chaines(void)
{
    char s[] = ",un,,deux,", *r, b[8], *d;
    V(!strcmp(strtok_r(s, ",", &r), "un") && !strcmp(strtok_r(NULL, ",", &r), "deux") && !strtok_r(NULL, ",", &r) && !strtok_r(NULL, ",", &r));
    V(strlcpy(b, "abcdefghij", sizeof b) == 10 && !strcmp(b, "abcdefg"));
    V(strlcpy(b, "ab", sizeof b) == 2 && strlcat(b, "cdefghij", sizeof b) == 10 && !strcmp(b, "abcdefg"));
    char *f;
    errno = 0;
    V(strtoll("-9223372036854775808", NULL, 10) == LONG_MIN && !errno);
    V(strtoll("9223372036854775808", NULL, 10) == LONG_MAX && errno == ERANGE);
    errno = 0;
    V(strtoull("18446744073709551615", NULL, 10) == ULONG_MAX && !errno && strtoull("18446744073709551616", NULL, 10) == ULONG_MAX && errno == ERANGE);
    V(strtol("0x1fz", &f, 0) == 31 && *f == 'z' && strtol("017", NULL, 0) == 15 && strtol("0x", &f, 16) == 0 && *f == 'x');
    V(strtol("  -12", &f, 10) == -12 && !*f && strtoul("-1", NULL, 10) == ULONG_MAX);
    V(strtol("abc", &f, 10) == 0 && !strcmp(f, "abc") && atoll("77") == 77 && llabs(-5) == 5 && lldiv(-7, 2).rem == -1);
    V(asprintf(&d, "%s-%d", "x", 42) == 4 && !strcmp(d, "x-42"));
    free(d);
}
static void dates(void)
{
    struct tm t = { 0 }, u;
    char b[32], *f;
    time_t z = 86400 + 3661;
    f = strptime("2026-12-27 13:05:09 reste", "%Y-%m-%d %H:%M:%S", &t);
    V(f && !strcmp(f, " reste") && t.tm_year == 126 && t.tm_mon == 11 && t.tm_mday == 27 && t.tm_hour == 13 && t.tm_min == 5 && t.tm_sec == 9);
    V(strptime("Sunday 3 feb 99 12:30 am", "%a %e %b %y %I:%M %p", &t) && t.tm_wday == 0 && t.tm_mon == 1 && t.tm_year == 99 && t.tm_hour == 0);
    V(strptime("1:02:03 PM", "%r", &t) && t.tm_hour == 13 && !strptime("13/40/01", "%D", &t) && !strptime("abc", "%d", &t));
    V(gmtime_r(&z, &u) == &u && u.tm_mday == 2 && u.tm_hour == 1 && !strcmp(asctime_r(&u, b), "Fri Jan  2 01:01:01 1970\n"));
    setenv("TZ", "UTC0", 1);
    V(!strcmp(ctime_r(&z, b), "Fri Jan  2 01:01:01 1970\n") && localtime_r(&z, &u)->tm_min == 1);
}
static void comptes(void)
{
    struct passwd p, *r;
    struct group g, *q;
    char b[512], c[4];
    V(getpwnam_r("root", &p, b, sizeof b, &r) == 0 && r == &p && p.pw_uid == 0 && !strcmp(p.pw_dir, getpwuid(0)->pw_dir));
    V(getpwuid_r(0, &p, b, sizeof b, &r) == 0 && r && !strcmp(p.pw_name, "root"));
    V(getpwnam_r("personne", &p, b, sizeof b, &r) == 0 && !r && getpwnam_r("root", &p, c, sizeof c, &r) == ERANGE && !r);
    V(getgrgid_r(0, &g, b, sizeof b, &q) == 0 && q && g.gr_gid == 0 && getgrnam_r(g.gr_name, &g, b + 256, 256, &q) == 0 && q);
    V(getgrnam_r("aucun", &g, b, sizeof b, &q) == 0 && !q);
}
static void ajoutees(void)
{
    struct tm t = { .tm_year = 70, .tm_mon = 0, .tm_mday = 2, .tm_sec = 61 };
    V(timegm(&t) == 86461 && t.tm_min == 1 && t.tm_sec == 1);
    wchar_t *w = 0; size_t n = 0;
    FILE *f = open_wmemstream(&w, &n);
    V(f);
    for (int i = 0; i < 100; i++) fputc('a' + i % 26, f);
    V(!fflush(f) && n == 100 && w[0] == 'a' && w[99] == 'a' + 99 % 26 && w[100] == 0);
    V(!fseek(f, 1, SEEK_SET) && fputc(0xe9, f) != EOF && !fclose(f) && w[1] == 0xe9 && n == 2);
    free(w);
    locale_t l = newlocale(LC_ALL_MASK, "C", (locale_t)0);
    V(!strcmp(getlocalename_l(LC_TIME, l), "C") && !getlocalename_l(99, l));
    V(!strcmp(gettext_l("un", l), "un") && !strcmp(dgettext_l("d", "un", l), "un") && !strcmp(dcgettext_l("d", "un", LC_MESSAGES, l), "un"));
    V(!strcmp(ngettext_l("un", "des", 2, l), "des") && !strcmp(dngettext_l("d", "un", "des", 1, l), "un") && !strcmp(dcngettext_l("d", "un", "des", 0, LC_MESSAGES, l), "des"));
    freelocale(l);
    errno = 0;
    V(posix_devctl(-1, 0, 0, 0, 0) == EBADF && errno == 0);
}
int main(void)
{
    alarm(60);
    options();
    tuyaux();
    descripteurs();
    chaines();
    dates();
    comptes();
    ajoutees();
    printf("essai_base : %d/%d\n", nombre - fautes, nombre);
    return fautes != 0;
}
