/* essais des appels *at, des flux en memoire, des locales et des mutex robustes */
#include <libc.h>
#include <pthread.h>
#include <wchar.h>
#include <sys/mman.h>

static int fautes, nombre;
#define V(c) do { nombre++; if (!(c)) { printf("ECHEC essai_if ligne %d (errno %d)\n", __LINE__, errno); fautes++; } } while (0)

static void repertoires(void)
{
    struct stat s; char b[64];
    mkdir("/tmp/at", 0777); chdir("/tmp");
    int d = open("/tmp/at", O_RDONLY | O_DIRECTORY);
    V(d >= 0);
    int f = openat(d, "f", O_CREAT | O_WRONLY, 0640);
    V(f >= 0 && write(f, "abc", 3) == 3);
    V(!fstatat(d, "f", &s, 0) && s.st_size == 3 && (s.st_mode & 0777) == 0640 && stat("/tmp/f", &s) < 0);
    V(openat(f, "x", O_RDONLY) < 0 && errno == ENOTDIR);
    V(openat(99, "x", O_RDONLY) < 0 && errno == EBADF);
    int g = openat(99, "/tmp/at/f", O_RDONLY); V(g >= 0); close(g);
    g = openat(AT_FDCWD, "at/f", O_RDONLY); V(g >= 0); close(g);
    V(!mkdirat(d, "sous", 0755) && !mkfifoat(d, "tube", 0600));
    V(!fstatat(d, "tube", &s, 0) && S_ISFIFO(s.st_mode));
    V(!symlinkat("f", d, "l") && readlinkat(d, "l", b, sizeof b) == 1 && b[0] == 'f');
    V(!fstatat(d, "l", &s, AT_SYMLINK_NOFOLLOW) && S_ISLNK(s.st_mode));
    V(!fstatat(d, "l", &s, 0) && S_ISREG(s.st_mode));
    g = openat(d, "l2", O_CREAT | O_WRONLY, 0600); close(g);
    V(!symlinkat("neuf", d, "pend") && (g = openat(d, "pend", O_CREAT | O_WRONLY, 0600)) >= 0 && !fstatat(d, "neuf", &s, 0)); close(g);
    V(!renameat(d, "l2", d, "sous/l3") && !fstatat(d, "sous/l3", &s, 0));
    V(!linkat(d, "l", d, "dur", AT_SYMLINK_FOLLOW) && !fstatat(d, "dur", &s, AT_SYMLINK_NOFOLLOW) && S_ISREG(s.st_mode) && s.st_nlink == 2);
    V(!linkat(d, "l", d, "dur2", 0) && !fstatat(d, "dur2", &s, AT_SYMLINK_NOFOLLOW) && S_ISLNK(s.st_mode));
    V(!fchmodat(d, "f", 0600, 0) && !fstatat(d, "f", &s, 0) && (s.st_mode & 0777) == 0600);
    V(fchmodat(d, "l", 0600, AT_SYMLINK_NOFOLLOW) < 0 && errno == ENOTSUP);
    V(!fchownat(d, "l", 7, 7, AT_SYMLINK_NOFOLLOW) && !fstatat(d, "l", &s, AT_SYMLINK_NOFOLLOW) && s.st_uid == 7);
    V(!faccessat(d, "f", R_OK, 0) && !faccessat(d, "f", R_OK, AT_EACCESS) && faccessat(d, "absent", F_OK, 0) < 0 && errno == ENOENT);
    struct timespec t[2] = { { 1000, 0 }, { 2000, 0 } };
    V(!utimensat(d, "f", t, 0) && !stat("at/f", &s) && s.st_atime == 1000 && s.st_mtime == 2000);
    t[0].tv_nsec = UTIME_OMIT; t[1].tv_sec = 3000;
    V(!futimens(f, t) && !fstat(f, &s) && s.st_atime == 1000 && s.st_mtime == 3000);
    V(!utimensat(d, "f", NULL, 0) && !stat("at/f", &s) && s.st_mtime > 3000);
    V(!unlinkat(d, "dur", 0) && unlinkat(d, "sous", 0) < 0 && !unlinkat(d, "sous/l3", 0) && !unlinkat(d, "sous", AT_REMOVEDIR));
    V(!fchdir(d) && getcwd(b, sizeof b) && !strcmp(b, "/tmp/at"));
    V(fchdir(f) < 0 && errno == ENOTDIR);
    struct dirent **liste;
    int n = scandir(".", &liste, NULL, alphasort), trie = 1;
    V(n > 4);
    for (int i = 1; i < n; i++) trie &= strcmp(liste[i - 1]->d_name, liste[i]->d_name) < 0;
    V(trie);
    for (int i = 0; i < n; i++) free(liste[i]);
    free(liste);
    DIR *r = fdopendir(open(".", O_RDONLY));
    V(r && dirfd(r) >= 0 && readdir(r)); closedir(r);
    V(!fdopendir(f) && errno == ENOTDIR);
    char m[] = "/tmp/atXXXXXX";
    V(mkdtemp(m) && !stat(m, &s) && S_ISDIR(s.st_mode) && (s.st_mode & 0777) == 0700 && !rmdir(m));
    const char *const noms[] = { "f", "tube", "l", "pend", "neuf", "dur2" };
    for (int i = 0; i < 6; i++) unlinkat(d, noms[i], 0);
    chdir("/tmp"); V(!rmdir("at"));
    close(f); close(d);
}
static void flux_et_chaines(void)
{
    char *p = NULL, *l = NULL; size_t n = 0, cap = 0;
    FILE *f = open_memstream(&p, &n);
    V(f && fprintf(f, "un %d\ndeux\n", 1) > 0 && !fflush(f) && n == 10 && !strcmp(p, "un 1\ndeux\n"));
    for (int i = 0; i < 500; i++) fputs("0123456789", f);
    V(!fclose(f) && n == 5010 && strlen(p) == 5010);
    f = fmemopen(p, 10, "r");
    V(f && getline(&l, &cap, f) == 5 && !strcmp(l, "un 1\n") && getline(&l, &cap, f) == 5 && getline(&l, &cap, f) == -1 && feof(f));
    V(!fseek(f, 0, SEEK_SET) && getdelim(&l, &cap, ' ', f) == 3 && !strcmp(l, "un "));
    V(ftell(f) == 3); fclose(f);
    char t[8] = "abc";
    f = fmemopen(t, sizeof t, "a");
    V(f && fputs("de", f) >= 0 && !fclose(f) && !strcmp(t, "abcde"));
    f = fmemopen(t, sizeof t, "w");
    V(f && fputs("0123456789", f) >= 0 && fclose(f) == EOF && !memcmp(t, "01234567", 8));
    f = fmemopen(NULL, 32, "w+");
    V(f && fputs("xyz", f) >= 0 && !fseek(f, 0, SEEK_SET) && fgetc(f) == 'x' && !fclose(f));
    free(p); free(l);
    char b[16];
    V(strnlen("abc", 2) == 2 && stpcpy(b, "ab") == b + 2 && stpncpy(b, "a", 4) == b + 1 && !b[3]);
    V(memccpy(b, "a:b", ':', 3) == b + 2);
    char opts[] = "ro,taille=4,autre", *o = opts, *val;
    char *const cles[] = { "ro", "taille", NULL };
    V(getsubopt(&o, cles, &val) == 0 && !val);
    V(getsubopt(&o, cles, &val) == 1 && !strcmp(val, "4"));
    V(getsubopt(&o, cles, &val) == -1 && !strcmp(val, "autre") && !*o);
    const char *src = "abc"; wchar_t w[8];
    V(mbsnrtowcs(w, &src, 2, 8, NULL) == 2 && w[1] == 'b' && *src == 'c');
    const wchar_t *ws = L"xy"; V(wcsnrtombs(b, &ws, 3, 16, NULL) == 2 && !ws && !strcmp(b, "xy"));
    V(!wcscasecmp(L"AbC", L"aBc") && wcsncasecmp(L"ab", L"ac", 2) < 0);
    V(strsignal(SIGTERM) && strstr(strsignal(99), "99"));
    locale_t c = newlocale(LC_ALL_MASK, "C", (locale_t)0);
    V(c && !newlocale(LC_ALL_MASK, "fr_FR", (locale_t)0) && errno == ENOENT);
    V(uselocale((locale_t)0) == LC_GLOBAL_LOCALE && uselocale(c) == LC_GLOBAL_LOCALE && uselocale((locale_t)0) == c);
    V(isdigit_l('4', c) && toupper_l('a', c) == 'A' && !strcasecmp_l("A", "a", c));
    V(uselocale(LC_GLOBAL_LOCALE) == c); freelocale(c);
}

static pthread_mutex_t *partage;
static void *meurt_avec(void *m) { pthread_mutex_lock(m); return NULL; }
static void robustes(void)
{
    pthread_mutexattr_t a; pthread_mutex_t m; pthread_t t; int v;
    pthread_mutexattr_init(&a);
    V(!pthread_mutexattr_setrobust(&a, PTHREAD_MUTEX_ROBUST) && !pthread_mutexattr_getrobust(&a, &v) && v == PTHREAD_MUTEX_ROBUST);
    pthread_mutex_init(&m, &a);
    pthread_create(&t, NULL, meurt_avec, &m); pthread_join(t, NULL);
    V(pthread_mutex_lock(&m) == EOWNERDEAD);
    V(!pthread_mutex_consistent(&m) && !pthread_mutex_unlock(&m) && !pthread_mutex_lock(&m) && !pthread_mutex_unlock(&m));
    pthread_create(&t, NULL, meurt_avec, &m); pthread_join(t, NULL);
    V(pthread_mutex_trylock(&m) == EOWNERDEAD && !pthread_mutex_unlock(&m));
    V(pthread_mutex_lock(&m) == ENOTRECOVERABLE && pthread_mutex_consistent(&m) == EINVAL);
    /* partage entre processus : le proprietaire est tue pendant qu'on l'attend */
    partage = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    V(partage != MAP_FAILED);
    pthread_mutexattr_setpshared(&a, PTHREAD_PROCESS_SHARED);
    pthread_mutex_init(partage, &a);
    for (int tue = 0; tue < 2; tue++) {
        int tube[2]; char c; pipe(tube);
        pid_t p = fork();
        if (!p) {
            pthread_mutex_lock(partage);
            write(tube[1], "o", 1);
            struct timespec d = { 0, 200000000 }; nanosleep(&d, NULL);
            if (tue) kill(getpid(), SIGKILL);
            _exit(0);
        }
        V(read(tube[0], &c, 1) == 1);
        V(pthread_mutex_lock(partage) == EOWNERDEAD);       /* attend, puis herite */
        V(!pthread_mutex_consistent(partage) && !pthread_mutex_unlock(partage));
        waitpid(p, NULL, 0); close(tube[0]); close(tube[1]);
    }
}
int main(void)
{
    alarm(20);
    repertoires();
    flux_et_chaines();
    robustes();
    printf("essai_if : %d/%d\n", nombre - fautes, nombre);
    return fautes != 0;
}
