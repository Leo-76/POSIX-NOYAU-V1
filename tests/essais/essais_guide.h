/* Essais des interfaces ajoutees d'apres le guide (chapitres 3 a 9) */
static void g_flux(void)
{
    FILE *f = fopen("/tmp/f", "w"); VRAI(f);
    VRAI(fprintf(f, "%d %s\n", 42, "mots") == 8 && fputs("ligne\n", f) >= 0 && fputc('x', f) == 'x');
    VRAI(!fclose(f)); f = fopen("/tmp/f", "r"); VRAI(f && fileno(f) > 2);
    int n; char m[16]; VRAI(fscanf(f, "%d %15s", &n, m) == 2 && n == 42 && !strcmp(m, "mots"));
    VRAI(fgetc(f) == '\n' && fgets(m, sizeof m, f) && !strcmp(m, "ligne\n"));
    long p = ftell(f); VRAI(p == 14 && fgetc(f) == 'x' && fgetc(f) == EOF && feof(f) && !ferror(f));
    VRAI(!fseek(f, p, SEEK_SET) && !feof(f) && getc(f) == 'x' && ungetc('y', f) == 'y' && getc(f) == 'y');
    rewind(f); VRAI(fread(m, 1, 2, f) == 2 && m[0] == '4');
    VRAI(fputc('z', f) == EOF && ferror(f)); clearerr(f); VRAI(!ferror(f)); fclose(f);
    f = fopen("/tmp/f", "a+"); VRAI(f); fputs("FIN", f); fflush(f); VRAI(!fseek(f, -3, SEEK_END) && fread(m, 1, 3, f) == 3 && !memcmp(m, "FIN", 3)); fclose(f);
    VRAI(!remove("/tmp/f") && !fopen("/tmp/f", "r") && errno == ENOENT);
    f = tmpfile(); VRAI(f && fputs("t", f) >= 0); rewind(f); VRAI(fgetc(f) == 't'); fclose(f);
}
static void g_tampon(void)
{
    int t[2]; pipe(t); char b[8];
    FILE *f = fdopen(t[1], "w"); VRAI(f); fputs("abc", f);
    fcntl(t[0], F_SETFL, O_NONBLOCK); ERREUR(read(t[0], b, 8), EAGAIN);      /* encore dans le tampon */
    VRAI(!fflush(f) && read(t[0], b, 8) == 3);
}
static void g_formats(void)
{
    char t[64]; int a, b; unsigned x; char m[8], c; long l;
    VRAI(sprintf(t, "%5d|%-3s|%x", -7, "a", 255) == 12 && !strcmp(t, "   -7|a  |ff"));
    VRAI(sscanf("12 -0x1f ab:CD 9999999999", "%d %i %[a-z]:%*s %ld", &a, &b, m, &l) == 4 && a == 12 && b == -31 && !strcmp(m, "ab") && l == 9999999999L);
    VRAI(sscanf("ff z", "%x %c", &x, &c) == 2 && x == 255 && c == 'z');
    VRAI(sscanf("", "%d", &a) == EOF && sscanf("abc", "%d", &a) == 0);
}
static void g_troncature(void)
{
    char t[4]; VRAI(snprintf(t, 4, "%s|%d", "abcdef", 123456) == 13 && !strcmp(t, "abc"));
    VRAI(snprintf(t, 0, "abc") == 3);
}
static int compare(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }
static void g_utilitaires(void)
{
    int v[200]; for (int i = 0; i < 200; i++) v[i] = (i * 73) % 200;
    qsort(v, 200, sizeof *v, compare); for (int i = 0; i < 200; i++) VRAI(v[i] == i);
    int c = 137; VRAI(*(int *)bsearch(&c, v, 200, sizeof *v, compare) == 137); c = 500; VRAI(!bsearch(&c, v, 200, sizeof *v, compare));
    char s[] = "a,b;;c"; VRAI(!strcmp(strtok(s, ",;"), "a") && !strcmp(strtok(0, ",;"), "b") && !strcmp(strtok(0, ",;"), "c") && !strtok(0, ",;"));
    VRAI(toupper('q') == 'Q' && ispunct('!') && strspn("aab", "a") == 2 && div(17, 3).rem == 2);
    srand(5); int r = rand(); srand(5); VRAI(rand() == r);
    VRAI(!strcmp(setlocale(LC_ALL, ""), "C") && !setlocale(LC_ALL, "fr_FR") && !strcmp(localeconv()->decimal_point, "."));
    int st = system("exit 6"); VRAI(WEXITSTATUS(st) == 6);
    st = fils(abort); VRAI(WIFSIGNALED(st) && WTERMSIG(st) == SIGABRT);
}
static void g_sauts(void)
{
    jmp_buf j; volatile int n = 0;
    int r = setjmp(j); if (++n < 3) longjmp(j, n);
    VRAI(r == 2 && n == 3);
    sigjmp_buf sj; sigset_t m, c; sigemptyset(&m); sigaddset(&m, SIGUSR2);
    if (!sigsetjmp(sj, 1)) { sigprocmask(SIG_BLOCK, &m, 0); siglongjmp(sj, 1); }
    sigprocmask(SIG_BLOCK, 0, &c); VRAI(!sigismember(&c, SIGUSR2));
}
static void g_temps(void)
{
    time_t t = 671556330;                      /* samedi 13 avril 1991, 15:25:30 UTC */
    struct tm *u = gmtime(&t);
    VRAI(u->tm_year == 91 && u->tm_mon == 3 && u->tm_mday == 13 && u->tm_wday == 6 && u->tm_yday == 102 && u->tm_hour == 15);
    VRAI(!strcmp(asctime(u), "Sat Apr 13 15:25:30 1991\n"));
    char b[64]; VRAI(strftime(b, sizeof b, "%A %d %B %Y %H:%M:%S %j %p", u) && !strcmp(b, "Saturday 13 April 1991 15:25:30 103 PM"));
    VRAI(strftime(b, 4, "%Y", u) == 0);
    setenv("TZ", "CET-1", 1);
    struct tm l = *localtime(&t); VRAI(l.tm_hour == 16 && mktime(&l) == t);
    l.tm_mday += 30; mktime(&l); VRAI(l.tm_mon == 4 && l.tm_mday == 13);
}
static void g_comptes(void)
{
    struct passwd *p = getpwnam("invite"); VRAI(p && p->pw_uid == 1000 && !strcmp(p->pw_dir, "/home/invite"));
    VRAI(!strcmp(getpwuid(0)->pw_name, "root") && !getpwnam("personne"));
    struct group *g = getgrnam("utilisateurs"); VRAI(g && g->gr_gid == 100 && !strcmp(g->gr_mem[0], "invite") && !g->gr_mem[1]);
    VRAI(!strcmp(getgrgid(1000)->gr_name, "invite"));
    char b[64]; VRAI(!strcmp(getlogin(), "root") && !strcmp(cuserid(b), "root") && !strcmp(ctermid(0), "/dev/tty"));
    VRAI(!strcmp(ttyname(0), "/dev/console") && !ttyname(100));
}
static void g_groupes(void)
{
    gid_t g[2] = { 100, 200 }, r[NGROUPS_MAX];
    int f = open("/tmp/g", O_CREAT | O_WRONLY, 0640); close(f); VRAI(!chown("/tmp/g", 0, 200));
    VRAI(!setgroups(2, g) && getgroups(0, 0) == 2); ERREUR(getgroups(1, r), EINVAL);
    pid_t p = fork();
    if (!p) {
        VRAI(!setgid(1000) && !setuid(1000)); VRAI(getgroups(NGROUPS_MAX, r) == 2 && r[1] == 200);
        VRAI(!access("/tmp/g", R_OK) && access("/tmp/g", W_OK)); ERREUR(setgroups(0, 0), EPERM); _exit(0);
    }
    int st; waitpid(p, &st, 0); VRAI(!st); unlink("/tmp/g");
}
static void g_limites(void)
{
    VRAI(sysconf(_SC_OPEN_MAX) == OPEN_MAX && sysconf(_SC_CLK_TCK) == CLK_TCK && sysconf(_SC_JOB_CONTROL) == 1 && sysconf(_SC_VERSION) == 199009L);
    ERREUR(sysconf(999), EINVAL);
    VRAI(pathconf("/tmp", _PC_NAME_MAX) == NAME_MAX && pathconf("/tmp", _PC_PIPE_BUF) >= 512);
    ERREUR(pathconf("/nexiste", _PC_NAME_MAX), ENOENT);
}
static void g_exec(void)
{
    pid_t p = fork(); if (!p) { execl("/bin/sh", "sh", "-c", "exit 4", (char *)0); _exit(99); }
    int st; waitpid(p, &st, 0); VRAI(WEXITSTATUS(st) == 4);
    p = fork(); if (!p) { char *e[] = { "N=5", 0 }; execle("/bin/sh", "sh", "-c", "exit $N", (char *)0, e); _exit(99); }
    waitpid(p, &st, 0); VRAI(WEXITSTATUS(st) == 5);
    int f = creat("/tmp/c", 0600); VRAI(f >= 0 && write(f, "a", 1) == 1); ERREUR(read(f, &st, 1), EBADF); unlink("/tmp/c");
}
static int verrou(int f, int cmd, int type, long debut, long lg) { struct flock l = { type, SEEK_SET, debut, lg, 0 }; return fcntl(f, cmd, &l); }
static void g_verrous(void)
{
    ecrit_fichier("/tmp/v", "0123456789");
    int f = open("/tmp/v", O_RDWR); VRAI(!verrou(f, F_SETLK, F_WRLCK, 0, 10));
    VRAI(!verrou(f, F_SETLK, F_UNLCK, 4, 2));                          /* coupe en deux */
    pid_t p = fork();
    if (!p) {
        int g = open("/tmp/v", O_RDWR); ERREUR(verrou(g, F_SETLK, F_RDLCK, 0, 1), EAGAIN);
        VRAI(!verrou(g, F_SETLK, F_WRLCK, 4, 2));
        struct flock l = { F_WRLCK, SEEK_SET, 7, 1, 0 }; VRAI(!fcntl(g, F_GETLK, &l));
        VRAI(l.l_type == F_WRLCK && l.l_start == 6 && l.l_len == 4 && l.l_pid == getppid());
        VRAI(!verrou(g, F_SETLKW, F_WRLCK, 0, 1)); _exit(0);            /* attend le pere */
    }
    usleep(100000); VRAI(!waitpid(p, 0, WNOHANG));
    close(open("/tmp/v", O_RDONLY));                                    /* fermer libere tout */
    int st; VRAI(waitpid(p, &st, 0) == p && !st); close(f); unlink("/tmp/v");
}
static void g_interblocage(void)
{
    ecrit_fichier("/tmp/i", "ab");
    int f = open("/tmp/i", O_RDWR), t[2]; pipe(t); VRAI(!verrou(f, F_SETLK, F_WRLCK, 0, 1));
    pid_t p = fork();
    if (!p) { VRAI(!verrou(f, F_SETLK, F_WRLCK, 1, 1)); write(t[1], "1", 1); VRAI(!verrou(f, F_SETLKW, F_WRLCK, 0, 1)); _exit(0); }
    char c; read(t[0], &c, 1); usleep(100000);
    ERREUR(verrou(f, F_SETLKW, F_WRLCK, 1, 1), EDEADLK);
    VRAI(!verrou(f, F_SETLK, F_UNLCK, 0, 0)); int st; VRAI(waitpid(p, &st, 0) == p && !st); unlink("/tmp/i");
}
static void g_termios(void)
{
    struct termios a, t; VRAI(!tcgetattr(0, &a)); ERREUR(tcgetattr(open("/dev/null", O_RDONLY), &t), ENOTTY);
    VRAI(cfgetispeed(&a) == B115200); t = a; VRAI(!cfsetispeed(&t, B9600) && !cfsetospeed(&t, B9600));
    t.c_lflag &= ~(ICANON | ECHO); t.c_cc[VMIN] = 0; t.c_cc[VTIME] = 0;
    VRAI(!tcsetattr(0, TCSAFLUSH, &t)); char c; VRAI(read(0, &c, 1) == 0);      /* MIN=0 TIME=0 */
    t.c_cc[VTIME] = 3; tcsetattr(0, TCSANOW, &t);
    struct tms x; clock_t d = times(&x); VRAI(read(0, &c, 1) == 0); d = times(&x) - d; VRAI(d >= 29 && d < 80);
    VRAI(!tcgetattr(0, &t) && cfgetospeed(&t) == B9600);
    VRAI(!tcsetattr(0, TCSADRAIN, &a) && !tcdrain(1) && !tcflush(0, TCIFLUSH) && !tcflow(1, TCOON) && !tcsendbreak(1, 0));
    ERREUR(tcflush(0, 9), EINVAL);
    VRAI(tcgetpgrp(0) > 1);
}
static void g_orphelins(void)
{
    /* un groupe orphelin avec un membre arrete recoit SIGHUP puis SIGCONT */
    int t[2]; pipe(t);
    pid_t p = fork();
    if (!p) {
        pid_t q = fork();
        if (!q) {
            setpgid(0, 0); pose(SIGHUP, note, 0); recus = 0; raise(SIGSTOP);
            write(t[1], recus == 1 && dernier == SIGHUP ? "o" : "n", 1); _exit(0);
        }
        setpgid(q, q); waitpid(q, 0, WUNTRACED); _exit(0);
    }
    close(t[1]); waitpid(p, 0, 0); char c = 0; VRAI(read(t[0], &c, 1) == 1 && c == 'o');
}
