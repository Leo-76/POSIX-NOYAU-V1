/* Essais automatiques des appels POSIX, executes dans le noyau.
   Chaque essai tourne dans un processus fils : un plantage n'arrete pas la serie. */
#include <spawn.h>
#include <libc.h>

#define VRAI(c) do { if (!(c)) { printf("    %s:%d : faux : %s (errno %d)\n", __FILE__, __LINE__, #c, errno); _exit(1); } } while (0)
#define ERREUR(appel, e) do { errno = 0; VRAI((appel) == -1); VRAI(errno == (e)); } while (0)

static int fils(void (*f)(void))
{
    pid_t p = fork(); VRAI(p >= 0);
    if (!p) { f(); _exit(0); }
    int st; VRAI(waitpid(p, &st, 0) == p);
    return st;
}
static void ecrit_fichier(const char *p, const char *t) { int f = open(p, O_WRONLY | O_CREAT | O_TRUNC, 0644); VRAI(f >= 0); VRAI(write(f, t, strlen(t)) == (ssize_t)strlen(t)); close(f); }
static int contient(const char *p, const char *t) { char b[256]; int f = open(p, O_RDONLY); if (f < 0) return 0; ssize_t n = read(f, b, 255); close(f); if (n < 0) return 0; b[n] = 0; return !strcmp(b, t); }
static volatile int recus, dernier;
static void note(int s) { recus++; dernier = s; }
static void pose(int s, sighandler_t h, u64 drapeaux) { struct sigaction a = { h, drapeaux, 0, 0 }; VRAI(!sigaction(s, &a, 0)); }

/* ---------- processus ---------- */
static void sort_42(void) { _exit(42); }
static void p_fork_wait(void) { int st = fils(sort_42); VRAI(WIFEXITED(st) && WEXITSTATUS(st) == 42); ERREUR(wait(0), ECHILD); }
static void p_memoire_separee(void)
{
    static int global = 1; int local = 2; char *tas = malloc(8); strcpy(tas, "pere");
    pid_t p = fork();
    if (!p) { global = 10; local = 20; strcpy(tas, "fils"); _exit(0); }
    waitpid(p, 0, 0); VRAI(global == 1 && local == 2 && !strcmp(tas, "pere"));
}
static void p_identifiants(void)
{
    pid_t moi = getpid();
    pid_t p = fork();
    if (!p) { VRAI(getppid() == moi && getpid() != moi && getpgrp() == getpgid(moi)); _exit(0); }
    int st; waitpid(p, &st, 0); VRAI(st == 0);
}
static void p_wnohang(void)
{
    pid_t p = fork();
    if (!p) { pause(); _exit(0); }
    VRAI(waitpid(p, 0, WNOHANG) == 0);
    VRAI(!kill(p, SIGKILL));
    int st; VRAI(waitpid(p, &st, 0) == p); VRAI(WIFSIGNALED(st) && WTERMSIG(st) == SIGKILL);
}
static void p_orphelin(void)
{
    int t[2]; VRAI(!pipe(t));
    pid_t p = fork();
    if (!p) { if (!fork()) { while (getppid() != 1) usleep(10000); write(t[1], "1", 1); } _exit(0); }
    waitpid(p, 0, 0); char c = 0; VRAI(read(t[0], &c, 1) == 1 && c == '1');
}
static void p_exec_argv_env(void)
{
    int t[2]; VRAI(!pipe(t));
    pid_t p = fork();
    if (!p) {
        dup2(t[1], 1); close(t[0]); close(t[1]);
        char *av[] = { "sh", "-c", "echo $COULEUR deux", 0 }, *ev[] = { "COULEUR=bleu", "PATH=/bin", 0 };
        execve("/bin/sh", av, ev); _exit(99);
    }
    close(t[1]); char b[32]; int n = 0; ssize_t r;
    while ((r = read(t[0], b + n, sizeof b - 1 - n)) > 0) n += r;
    b[n] = 0; VRAI(!strcmp(b, "bleu deux\n")); int st; waitpid(p, &st, 0); VRAI(st == 0);
}
static void p_exec_erreurs(void)
{
    char *av[] = { "x", 0 };
    ERREUR(execv("/bin/nexiste", av), ENOENT);
    ecrit_fichier("/tmp/pasexec", "texte");
    ERREUR(execv("/tmp/pasexec", av), EACCES);
    chmod("/tmp/pasexec", 0755);
    ERREUR(execv("/tmp/pasexec", av), ENOEXEC);
    ERREUR(execve("/bin/true", (char **)8, 0), EFAULT);
    unlink("/tmp/pasexec");
}
static void p_script(void)
{
    ecrit_fichier("/tmp/script", "#!/bin/sh\nexit $#\n"); chmod("/tmp/script", 0755);
    pid_t p = fork();
    if (!p) { execlp("/tmp/script", "script", "a", "b", "c", (char *)0); _exit(99); }
    int st; waitpid(p, &st, 0); VRAI(WEXITSTATUS(st) == 3); unlink("/tmp/script");
}
static void p_cloexec(void)
{
    int f = open("/dev/null", O_RDONLY), g = fcntl(f, F_DUPFD, 9); VRAI(g >= 9);
    VRAI(!fcntl(g, F_SETFD, FD_CLOEXEC) && fcntl(g, F_GETFD, 0) == FD_CLOEXEC && !fcntl(f, F_GETFD, 0));
    pid_t p = fork();
    if (!p) { execlp("sh", "sh", "-c", "echo x > /dev/null", (char *)0); _exit(99); }
    int st; waitpid(p, &st, 0); VRAI(st == 0);
}
static void p_memoire_rendue(void)
{
    struct meminfo a, b;
    syscall(SYS_meminfo, (long)&a, 0, 0);
    for (int i = 0; i < 100; i++) {
        pid_t p = fork(); VRAI(p >= 0);
        if (!p) { if (i & 1) execlp("true", "true", (char *)0); int t[2]; pipe(t); open("/etc/motd", O_RDONLY); _exit(0); }
        int st; VRAI(waitpid(p, &st, 0) == p && st == 0);
    }
    syscall(SYS_meminfo, (long)&b, 0, 0);
    VRAI(a.pages_libres == b.pages_libres && a.procs == b.procs && a.fichiers == b.fichiers && a.inodes == b.inodes);
}
static void faute_nul(void) { *(volatile int *)0 = 1; }
static void faute_noyau(void) { *(volatile int *)0x100000 = 1; }
static void faute_code(void) { *(volatile char *)(void *)faute_code = 0; }
static void faute_div(void) { volatile int a = 10, z = 0; a = a / z; }
static void p_protection(void)
{
    int st = fils(faute_nul); VRAI(WIFSIGNALED(st) && WTERMSIG(st) == SIGSEGV);
    st = fils(faute_noyau); VRAI(WTERMSIG(st) == SIGSEGV);
    st = fils(faute_code); VRAI(WTERMSIG(st) == SIGSEGV);
    st = fils(faute_div); VRAI(WTERMSIG(st) == SIGFPE);
    int f = open("/etc/motd", O_RDONLY);
    ERREUR(read(f, (void *)0x100000, 8), EFAULT);          /* le noyau refuse sa propre memoire */
    ERREUR(write(1, (void *)0x100000, 8), EFAULT);
    ERREUR(read(f, (void *)faute_code, 8), EFAULT);        /* et le code en lecture seule */
}
static void p_malloc(void)
{
    char *v[64];
    for (int i = 0; i < 64; i++) { v[i] = malloc(100 + i * 37); VRAI(v[i]); memset(v[i], i, 100 + i * 37); }
    for (int i = 0; i < 64; i++) VRAI(v[i][99] == i);
    for (int i = 0; i < 64; i++) free(v[i]);
    char *g = malloc(200000); VRAI(g); g[199999] = 1;
}
static void p_temps(void)
{
    struct tms t; clock_t a = times(&t); usleep(100000); VRAI(times(&t) - a >= 10);
    VRAI(time(0) > 1700000000);
    struct utsname u; VRAI(!uname(&u) && !strcmp(u.sysname, "POSIX-NOYAU"));
}

/* ---------- fichiers ---------- */
static void f_ecrit_lit(void)
{
    int f = open("/tmp/a", O_RDWR | O_CREAT | O_EXCL, 0600); VRAI(f >= 0);
    ERREUR(open("/tmp/a", O_CREAT | O_EXCL, 0600), EEXIST);
    VRAI(write(f, "bonjour", 7) == 7); VRAI(lseek(f, 0, SEEK_SET) == 0);
    char b[16]; VRAI(read(f, b, 16) == 7 && !memcmp(b, "bonjour", 7)); VRAI(read(f, b, 16) == 0);
    VRAI(lseek(f, -4, SEEK_END) == 3); VRAI(read(f, b, 2) == 2 && b[0] == 'j');
    ERREUR(lseek(f, -1, SEEK_SET), EINVAL);
    close(f); ERREUR(read(f, b, 1), EBADF); unlink("/tmp/a");
}
static void f_trou_et_troncature(void)
{
    int f = open("/tmp/t", O_RDWR | O_CREAT, 0600);
    VRAI(lseek(f, 10000, SEEK_SET) == 10000); VRAI(write(f, "z", 1) == 1);
    struct stat s; VRAI(!fstat(f, &s) && s.st_size == 10001);
    char b[2] = { 1, 1 }; lseek(f, 5000, SEEK_SET); VRAI(read(f, b, 1) == 1 && b[0] == 0);
    VRAI(!ftruncate(f, 3) && !fstat(f, &s) && s.st_size == 3);
    close(f); f = open("/tmp/t", O_WRONLY | O_TRUNC); VRAI(!fstat(f, &s) && s.st_size == 0); unlink("/tmp/t");
}
static void f_position_partagee(void)
{
    ecrit_fichier("/tmp/p", "abcdef");
    int f = open("/tmp/p", O_RDONLY), g = dup(f); char c;
    read(f, &c, 1); VRAI(c == 'a'); read(g, &c, 1); VRAI(c == 'b');
    pid_t p = fork(); if (!p) { read(f, &c, 1); _exit(c != 'c'); }
    int st; waitpid(p, &st, 0); VRAI(st == 0); read(g, &c, 1); VRAI(c == 'd');
    int h = open("/tmp/p", O_RDONLY); read(h, &c, 1); VRAI(c == 'a'); unlink("/tmp/p");
}
static void f_ajout(void)
{
    ecrit_fichier("/tmp/o", "1");
    int f = open("/tmp/o", O_WRONLY | O_APPEND); lseek(f, 0, SEEK_SET); write(f, "2", 1); close(f);
    VRAI(contient("/tmp/o", "12")); unlink("/tmp/o");
}
static void f_repertoires(void)
{
    char d[PATH_MAX];
    VRAI(!mkdir("/tmp/d", 0755)); ERREUR(mkdir("/tmp/d", 0755), EEXIST);
    VRAI(!chdir("/tmp/d")); VRAI(!mkdir("e", 0755) && !chdir("e"));
    VRAI(getcwd(d, sizeof d) && !strcmp(d, "/tmp/d/e"));
    ecrit_fichier("../f", "x"); VRAI(contient("/tmp/d/f", "x"));
    ERREUR(rmdir("/tmp/d"), ENOTEMPTY);
    ERREUR(open("../f/y", O_RDONLY), ENOTDIR);
    ERREUR(unlink("/tmp/d/e"), EPERM);
    VRAI(!chdir("/")); VRAI(!rmdir("/tmp/d/e") && !unlink("/tmp/d/f") && !rmdir("/tmp/d"));
    ERREUR(chdir("/tmp/d"), ENOENT);
    ERREUR(rmdir("/"), EBUSY);
}
static void f_readdir(void)
{
    mkdir("/tmp/r", 0755); ecrit_fichier("/tmp/r/un", ""); ecrit_fichier("/tmp/r/deux", "");
    DIR *d = opendir("/tmp/r"); VRAI(d);
    int n = 0, vus = 0; struct dirent *e;
    while ((e = readdir(d))) { n++; vus |= !strcmp(e->d_name, ".") ? 1 : !strcmp(e->d_name, "..") ? 2 : !strcmp(e->d_name, "un") ? 4 : !strcmp(e->d_name, "deux") ? 8 : 16; }
    VRAI(n == 4 && vus == 15);
    rewinddir(d); VRAI(readdir(d)); closedir(d);
    unlink("/tmp/r/un"); unlink("/tmp/r/deux"); VRAI(!rmdir("/tmp/r"));
}
static void f_liens(void)
{
    struct stat a, b;
    ecrit_fichier("/tmp/l1", "lien");
    VRAI(!link("/tmp/l1", "/tmp/l2")); VRAI(!stat("/tmp/l1", &a) && !stat("/tmp/l2", &b) && a.st_ino == b.st_ino && b.st_nlink == 2);
    VRAI(!unlink("/tmp/l1")); VRAI(contient("/tmp/l2", "lien"));
    int f = open("/tmp/l2", O_RDONLY); VRAI(!unlink("/tmp/l2"));      /* ouvert : les donnees restent */
    char t[8]; VRAI(read(f, t, 8) == 4); VRAI(!fstat(f, &a) && a.st_nlink == 0);
    ERREUR(stat("/tmp/l2", &b), ENOENT);
}
static void f_rename(void)
{
    ecrit_fichier("/tmp/x", "X"); ecrit_fichier("/tmp/y", "Y");
    VRAI(!rename("/tmp/x", "/tmp/y")); VRAI(contient("/tmp/y", "X") && access("/tmp/x", F_OK));
    mkdir("/tmp/m", 0755); mkdir("/tmp/n", 0755); mkdir("/tmp/m/s", 0755);
    ERREUR(rename("/tmp/m", "/tmp/m/s/z"), EINVAL);
    VRAI(!rename("/tmp/m/s", "/tmp/n/s"));
    char d[PATH_MAX]; chdir("/tmp/n/s"); chdir(".."); VRAI(getcwd(d, sizeof d) && !strcmp(d, "/tmp/n")); chdir("/");
    ERREUR(rename("/tmp/y", "/tmp/m"), EISDIR);
    rmdir("/tmp/n/s"); rmdir("/tmp/n"); rmdir("/tmp/m"); unlink("/tmp/y");
}
static void f_stat_umask(void)
{
    mode_t ancien = umask(027);
    int f = open("/tmp/u", O_CREAT | O_WRONLY, 0666); struct stat s; VRAI(!fstat(f, &s));
    VRAI(S_ISREG(s.st_mode) && (s.st_mode & 0777) == 0640 && s.st_nlink == 1 && s.st_uid == 0); umask(ancien);
    VRAI(!stat("/tmp", &s) && S_ISDIR(s.st_mode) && (s.st_mode & S_ISVTX));
    VRAI(!stat("/dev/null", &s) && S_ISCHR(s.st_mode));
    struct utimbuf u = { 1000, 2000 }; VRAI(!utime("/tmp/u", &u) && !stat("/tmp/u", &s) && s.st_atime == 1000 && s.st_mtime == 2000);
    unlink("/tmp/u");
}
static void f_droits(void)
{
    ecrit_fichier("/tmp/secret", "s"); chmod("/tmp/secret", 0600);
    mkdir("/tmp/ferme", 0700);
    VRAI(!setgid(1000) && !setuid(1000)); VRAI(getuid() == 1000 && geteuid() == 1000);
    ERREUR(open("/tmp/secret", O_RDONLY), EACCES);
    ERREUR(access("/tmp/secret", R_OK), EACCES);
    ERREUR(chmod("/tmp/secret", 0777), EPERM);
    ERREUR(chown("/tmp/secret", 1000, 1000), EPERM);
    ERREUR(open("/tmp/ferme/a", O_CREAT, 0600), EACCES);
    ERREUR(unlink("/tmp/secret"), EPERM);                   /* bit collant de /tmp */
    ERREUR(mkdir("/etc/z", 0755), EACCES);
    ERREUR(setuid(0), EPERM);
    ERREUR(kill(1, SIGTERM), EPERM);
}
static void f_droits_fin(void) { unlink("/tmp/secret"); rmdir("/tmp/ferme"); }
static void f_peripheriques(void)
{
    int n = open("/dev/null", O_RDWR), z = open("/dev/zero", O_RDONLY); char b[4] = { 1, 1, 1, 1 };
    VRAI(write(n, "abc", 3) == 3 && read(n, b, 4) == 0); VRAI(read(z, b, 4) == 4 && !b[0] && !b[3]);
    VRAI(!isatty(n) && isatty(0));
}
static void f_limites(void)
{
    int f, n = 0; while ((f = open("/dev/null", O_RDONLY)) >= 0) n++;
    VRAI(errno == EMFILE && n == OPEN_MAX - 3);
    for (f = 3; f < OPEN_MAX; f++) VRAI(!close(f));
    char long_[80]; memset(long_, 'a', 79); long_[0] = '/'; long_[79] = 0;
    ERREUR(open(long_, O_RDONLY), ENAMETOOLONG);
}

/* ---------- tubes ---------- */
static void t_simple(void)
{
    int t[2]; char b[16]; VRAI(!pipe(t));
    VRAI(write(t[1], "tube", 4) == 4); struct stat s; VRAI(!fstat(t[0], &s) && S_ISFIFO(s.st_mode));
    VRAI(read(t[0], b, 16) == 4 && !memcmp(b, "tube", 4));
    close(t[1]); VRAI(read(t[0], b, 16) == 0);
    ERREUR(lseek(t[0], 0, SEEK_SET), ESPIPE);
}
static void t_gros_volume(void)
{
    int t[2]; pipe(t);
    pid_t p = fork();
    if (!p) { close(t[0]); static char g[100000]; for (int i = 0; i < 100000; i++) g[i] = (char)(i % 251); VRAI(write(t[1], g, sizeof g) == sizeof g); _exit(0); }
    close(t[1]); char b[777]; long n = 0; ssize_t r;
    while ((r = read(t[0], b, sizeof b)) > 0) for (int i = 0; i < r; i++, n++) VRAI(b[i] == (char)(n % 251));
    VRAI(n == 100000); int st; waitpid(p, &st, 0); VRAI(st == 0);
}
static void t_sigpipe(void)
{
    int t[2]; pipe(t); close(t[0]);
    pose(SIGPIPE, note, 0); recus = 0;
    ERREUR(write(t[1], "x", 1), EPIPE); VRAI(recus == 1 && dernier == SIGPIPE);
    pose(SIGPIPE, SIG_DFL, 0);
    pid_t p = fork(); if (!p) { write(t[1], "x", 1); _exit(0); }
    int st; waitpid(p, &st, 0); VRAI(WIFSIGNALED(st) && WTERMSIG(st) == SIGPIPE);
}
static void t_non_bloquant(void)
{
    int t[2]; pipe(t); char b[4096];
    VRAI(!fcntl(t[0], F_SETFL, O_NONBLOCK) && !fcntl(t[1], F_SETFL, O_NONBLOCK));
    VRAI(fcntl(t[1], F_GETFL, 0) & O_NONBLOCK);
    ERREUR(read(t[0], b, 1), EAGAIN);
    VRAI(write(t[1], b, 4096) == 4096); ERREUR(write(t[1], b, 1), EAGAIN);
}
static void t_fifo(void)
{
    VRAI(!mkfifo("/tmp/fifo", 0600)); struct stat s; VRAI(!stat("/tmp/fifo", &s) && S_ISFIFO(s.st_mode));
    ERREUR(open("/tmp/fifo", O_WRONLY | O_NONBLOCK), ENXIO);
    pid_t p = fork();
    if (!p) { int f = open("/tmp/fifo", O_WRONLY); write(f, "fifo", 4); _exit(0); }
    int f = open("/tmp/fifo", O_RDONLY); char b[8]; VRAI(read(f, b, 8) == 4 && !memcmp(b, "fifo", 4)); VRAI(read(f, b, 8) == 0);
    waitpid(p, 0, 0); unlink("/tmp/fifo");
}
static void t_shell(void)
{
    pid_t p = fork();
    if (!p) { execlp("sh", "sh", "-c", "cd /tmp; echo un deux trois | cat | wc > s1; echo fin >> s1; false || echo ou >> s1; true && ls /tmp/s? >> s1", (char *)0); _exit(99); }
    int st; waitpid(p, &st, 0); VRAI(st == 0); VRAI(contient("/tmp/s1", "1 3 14\nfin\nou\n/tmp/s1\n")); unlink("/tmp/s1");
}

/* ---------- signaux ---------- */
static void s_gestionnaire(void)
{
    pose(SIGUSR1, note, 0); recus = 0;
    volatile long a = 123456789; VRAI(!raise(SIGUSR1)); VRAI(recus == 1 && dernier == SIGUSR1 && a == 123456789);
    VRAI(!raise(SIGUSR1) && recus == 2);
}
static void s_ignore_defaut(void)
{
    signal(SIGTERM, SIG_IGN); VRAI(!raise(SIGTERM));
    pid_t p = fork(); if (!p) { signal(SIGTERM, SIG_DFL); raise(SIGTERM); _exit(0); }
    int st; waitpid(p, &st, 0); VRAI(WIFSIGNALED(st) && WTERMSIG(st) == SIGTERM);
    struct sigaction a = { SIG_IGN, 0, 0, 0 }; ERREUR(sigaction(SIGKILL, &a, 0), EINVAL);
    ERREUR(kill(12345, 0), ESRCH); VRAI(!kill(getpid(), 0));
}
static void s_masque(void)
{
    sigset_t m, v, a;
    pose(SIGUSR1, note, 0); recus = 0;
    sigemptyset(&m); sigaddset(&m, SIGUSR1); VRAI(!sigprocmask(SIG_BLOCK, &m, &v));
    raise(SIGUSR1); raise(SIGUSR1); VRAI(recus == 0);
    VRAI(!sigpending(&a) && sigismember(&a, SIGUSR1) == 1 && !sigismember(&a, SIGUSR2));
    VRAI(!sigprocmask(SIG_SETMASK, &v, 0)); VRAI(recus == 1);      /* un seul exemplaire en attente */
}
static void s_sigsuspend(void)
{
    sigset_t m, v, c;
    pose(SIGUSR1, note, 0); recus = 0;
    sigemptyset(&m); sigaddset(&m, SIGUSR1); sigprocmask(SIG_BLOCK, &m, &v);
    pid_t p = fork(); if (!p) { kill(getppid(), SIGUSR1); _exit(0); }
    ERREUR(sigsuspend(&v), EINTR); VRAI(recus == 1);
    sigprocmask(SIG_BLOCK, 0, &c); VRAI(sigismember(&c, SIGUSR1) == 1);    /* masque retabli */
    waitpid(p, 0, 0);
}
static volatile sigset_t pendant;
static void regarde_masque(int s) { sigset_t c; sigprocmask(SIG_BLOCK, 0, &c); pendant = c; }
static void s_sa_mask_resethand(void)
{
    struct sigaction a = { regarde_masque, SA_RESETHAND, 0, 0 }, o;
    sigaddset(&a.sa_mask, SIGUSR2); VRAI(!sigaction(SIGUSR1, &a, 0)); raise(SIGUSR1);
    sigset_t p = pendant; VRAI(sigismember(&p, SIGUSR2) == 1 && sigismember(&p, SIGUSR1) == 1);
    VRAI(!sigaction(SIGUSR1, 0, &o) && o.sa_handler == SIG_DFL);
}
static void s_alarm_eintr(void)
{
    int t[2]; pipe(t); char c;
    pose(SIGALRM, note, 0); recus = 0;
    alarm(0);                      /* retire le garde-fou pose par le lanceur */
    VRAI(alarm(1) == 0); ERREUR(read(t[0], &c, 1), EINTR); VRAI(recus == 1 && dernier == SIGALRM);
    alarm(100); VRAI(alarm(0) == 100);
}
static void s_sa_restart(void)
{
    int t[2]; pipe(t); char c = 0;
    pose(SIGUSR1, note, SA_RESTART); recus = 0;
    pid_t p = fork();
    if (!p) { usleep(100000); kill(getppid(), SIGUSR1); usleep(100000); write(t[1], "r", 1); _exit(0); }
    VRAI(read(t[0], &c, 1) == 1 && c == 'r' && recus == 1); waitpid(p, 0, 0);
}
static void s_sigchld(void)
{
    pose(SIGCHLD, note, SA_RESTART); recus = 0;
    pid_t p = fork(); if (!p) _exit(0);
    VRAI(waitpid(p, 0, 0) == p); VRAI(recus == 1 && dernier == SIGCHLD);
    signal(SIGCHLD, SIG_IGN);
    p = fork(); if (!p) _exit(0);
    ERREUR(waitpid(p, 0, 0), ECHILD);       /* pas de zombie */
}
static void s_arret_reprise(void)
{
    int t[2]; pipe(t);
    pid_t p = fork();
    if (!p) { char c; read(t[0], &c, 1); _exit(c == 'k' ? 7 : 1); }
    int st;
    VRAI(!kill(p, SIGSTOP)); VRAI(waitpid(p, &st, WUNTRACED) == p); VRAI(WIFSTOPPED(st) && WSTOPSIG(st) == SIGSTOP);
    write(t[1], "k", 1); usleep(50000); VRAI(waitpid(p, &st, WNOHANG) == 0);      /* arrete : ne lit pas */
    VRAI(!kill(p, SIGCONT)); VRAI(waitpid(p, &st, 0) == p); VRAI(WIFEXITED(st) && WEXITSTATUS(st) == 7);
}
static void s_groupe(void)
{
    pid_t a = fork(); if (!a) { setpgid(0, 0); pause(); _exit(0); }
    setpgid(a, a);
    pid_t b = fork(); if (!b) { setpgid(0, a); pause(); _exit(0); }
    setpgid(b, a);
    VRAI(getpgid(a) == a && getpgid(b) == a);
    VRAI(!kill(-a, SIGTERM));
    int st, n = 0; while (waitpid(-a, &st, 0) > 0) { VRAI(WTERMSIG(st) == SIGTERM); n++; }
    VRAI(n == 2);
}
static void s_session(void)
{
    pid_t p = fork();
    if (!p) { VRAI(setsid() == getpid() && getsid(0) == getpid() && getpgrp() == getpid()); ERREUR(setsid(), EPERM); _exit(0); }
    int st; waitpid(p, &st, 0); VRAI(st == 0);
}

/* le noyau doit tuer le programme fautif, jamais paniquer */
static void s_adresse_hostile(void)
{
    pid_t p = fork();
    if (!p) { signal(SIGUSR1, (sighandler_t)0x8000000000000000UL); raise(SIGUSR1); _exit(0); }
    int st; waitpid(p, &st, 0); VRAI(WIFSIGNALED(st) && WTERMSIG(st) == SIGSEGV);
}
static void p_elf_hostile(void)
{
    static u64 e[15];                              /* en-tete ELF64 + un segment a une adresse aberrante */
    memcpy(e, "\177ELF\2\1\1", 7);
    e[2] = 2 | (62UL << 16) | (1UL << 32); e[3] = 0x40000000; e[4] = 64;
    e[6] = (56UL << 48) | (64UL << 32); e[7] = 1;
    e[8] = 1 | (5UL << 32); e[10] = 0xfffffffffffff000UL; e[12] = 64; e[13] = 0x2000;
    int f = open("/tmp/elf", O_WRONLY | O_CREAT, 0755); VRAI(write(f, e, sizeof e) == sizeof e); close(f);
    char *av[] = { "elf", 0 }; ERREUR(execv("/tmp/elf", av), ENOEXEC);
    unlink("/tmp/elf");
}

#include "essais_guide.h"

struct essai { const char *nom; void (*f)(void); };
#include "essais_fils.h"
#include "essais_ipc.h"
#include "essais_spawn.h"
static const struct essai essais[] = {
#define E(f, n) { n, f }
    E(s_fchmod, "fichiers : fchmod"),
    E(s_spawn, "processus : posix_spawn et actions sur les fichiers"),
    E(s_spawnattr, "processus : attributs de posix_spawn"),
    E(s_conseils, "memoire : posix_memalign, fadvise, fallocate, madvise"),
    E(p_fork_wait, "processus : fork, _exit, waitpid, ECHILD"),
    E(p_memoire_separee, "processus : memoire du fils separee"),
    E(p_identifiants, "processus : getpid, getppid, groupe herite"),
    E(p_wnohang, "processus : WNOHANG et mort par signal"),
    E(p_orphelin, "processus : orphelin adopte par init"),
    E(p_exec_argv_env, "processus : execve avec argv et envp"),
    E(p_exec_erreurs, "processus : erreurs d'execve"),
    E(p_script, "processus : script #! et execvp"),
    E(p_cloexec, "processus : F_DUPFD et FD_CLOEXEC"),
    E(p_protection, "processus : memoire protegee (SIGSEGV, SIGFPE, EFAULT)"),
    E(p_elf_hostile, "processus : executable forge refuse"),
    E(p_malloc, "processus : brk et malloc"),
    E(p_temps, "processus : times, time, uname"),
    E(p_memoire_rendue, "processus : 100 fork/exec sans fuite"),
    E(f_ecrit_lit, "fichiers : open, read, write, lseek, O_EXCL"),
    E(f_trou_et_troncature, "fichiers : trous, ftruncate, O_TRUNC"),
    E(f_position_partagee, "fichiers : position partagee par dup et fork"),
    E(f_ajout, "fichiers : O_APPEND"),
    E(f_repertoires, "fichiers : mkdir, rmdir, chdir, getcwd"),
    E(f_readdir, "fichiers : opendir, readdir, rewinddir"),
    E(f_liens, "fichiers : link, unlink d'un fichier ouvert"),
    E(f_rename, "fichiers : rename"),
    E(f_stat_umask, "fichiers : stat, umask, utime"),
    E(f_droits, "fichiers : droits, setuid, bit collant"),
    E(f_peripheriques, "fichiers : /dev/null, /dev/zero, isatty"),
    E(f_limites, "fichiers : EMFILE, ENAMETOOLONG"),
    E(t_simple, "tubes : pipe, fin de fichier, ESPIPE"),
    E(t_gros_volume, "tubes : 100 000 octets a travers un tube"),
    E(t_sigpipe, "tubes : SIGPIPE et EPIPE"),
    E(t_non_bloquant, "tubes : O_NONBLOCK et EAGAIN"),
    E(t_fifo, "tubes : FIFO nommee"),
    E(t_shell, "tubes : shell, redirections, && et ||"),
    E(s_gestionnaire, "signaux : gestionnaire et retour"),
    E(s_ignore_defaut, "signaux : SIG_IGN, SIG_DFL, kill(pid,0)"),
    E(s_masque, "signaux : sigprocmask, sigpending"),
    E(s_sigsuspend, "signaux : sigsuspend"),
    E(s_sa_mask_resethand, "signaux : sa_mask, SA_RESETHAND"),
    E(s_alarm_eintr, "signaux : alarm et EINTR"),
    E(s_sa_restart, "signaux : SA_RESTART"),
    E(s_sigchld, "signaux : SIGCHLD capture ou ignore"),
    E(s_arret_reprise, "signaux : SIGSTOP, SIGCONT, WUNTRACED"),
    E(s_groupe, "signaux : setpgid et kill d'un groupe"),
    E(s_adresse_hostile, "signaux : gestionnaire a une adresse hostile"),
    E(g_flux, "guide : FILE *, fopen, fseek, tmpfile, remove"),
    E(g_tampon, "guide : tampon, fdopen, fflush"),
    E(g_troncature, "guide : snprintf tronque"),
    E(g_formats, "guide : sprintf, sscanf"),
    E(g_utilitaires, "guide : qsort, strtok, locale, system, abort"),
    E(g_sauts, "guide : setjmp, sigsetjmp"),
    E(g_temps, "guide : gmtime, localtime, mktime, strftime"),
    E(g_comptes, "guide : passwd, group, getlogin, ttyname"),
    E(g_groupes, "guide : groupes supplementaires"),
    E(g_limites, "guide : sysconf, pathconf"),
    E(g_exec, "guide : execl, execle, creat"),
    E(g_verrous, "guide : verrous d'enregistrement (fcntl)"),
    E(g_interblocage, "guide : EDEADLK"),
    E(g_termios, "guide : termios, VMIN, VTIME, tcflush"),
    E(g_orphelins, "guide : groupe de processus orphelin"),
    E(s_session, "signaux : setsid"),
    E(m_anonyme, "memoire : mmap anonyme, prive et partage"),
    E(m_protections, "memoire : mprotect, SIGSEGV, SIGBUS"),
    E(m_objet_partage, "memoire : shm_open entre processus"),
    E(f_creation, "fils : create, join, mutex, errno propre"),
    E(f_conditions, "fils : variables de condition"),
    E(f_donnees_annulation, "fils : cles, once, annulation"),
    E(f_signaux_processus, "fils : pthread_kill, exit, fork"),
    E(i_semaphores, "semaphores : nommes, entre processus, delai"),
    E(i_messages, "files de messages : priorites, mq_notify"),
    E(i_aio, "aio : ecriture, lio_listio, annulation"),
    E(i_larges, "caracteres larges, catalogues, fmtmsg, ulimit"),
};

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    int n = sizeof essais / sizeof *essais, bons = 0;
    for (int i = 0; i < n; i++) {
        pid_t p = fork();
        if (!p) { alarm(15); essais[i].f(); _exit(0); }
        int st = 0; waitpid(p, &st, 0);
        if (essais[i].f == f_droits) f_droits_fin();
        bons += st == 0;
        printf("%s %s", st == 0 ? "OK   " : "ECHEC", essais[i].nom);
        if (WIFSIGNALED(st)) printf(" (signal %d)", WTERMSIG(st));
        printf("\n");
    }
    printf("BILAN %d/%d\n", bons, n);
    return bons != n;
}
