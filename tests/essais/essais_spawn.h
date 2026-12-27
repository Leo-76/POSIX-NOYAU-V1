/* fchmod et posix_spawn */
static void s_fchmod(void)
{
    int f = open("/tmp/fchmod", O_CREAT | O_TRUNC | O_WRONLY, 0600);
    struct stat s;
    VRAI(!fchmod(f, 0751)); VRAI(!fstat(f, &s) && (s.st_mode & 07777) == 0751 && S_ISREG(s.st_mode));
    VRAI(fchmod(31, 0600) == -1 && errno == EBADF);
    int t[2]; VRAI(!pipe(t)); VRAI(fchmod(t[0], 0600) == -1 && errno == EINVAL); close(t[0]); close(t[1]);
    pid_t p = fork();
    if (!p) { setuid(1000); _exit(fchmod(f, 0700) == -1 && errno == EPERM ? 0 : 1); }
    int st; waitpid(p, &st, 0); VRAI(WIFEXITED(st) && !WEXITSTATUS(st));
    close(f); unlink("/tmp/fchmod");
}
static int code_de(pid_t p) { int st; if (waitpid(p, &st, 0) != p || !WIFEXITED(st)) return -1; return WEXITSTATUS(st); }
static void s_spawn(void)
{
    pid_t p = 0; char *env[] = { "PATH=/bin", "MOT=transmis", 0 };
    char *av[] = { "sh", "-c", "echo $MOT; echo err >&2; exit 7", 0 };
    posix_spawn_file_actions_t a;
    VRAI(!posix_spawn_file_actions_init(&a));
    VRAI(!posix_spawn_file_actions_addopen(&a, 1, "/tmp/spawn", O_WRONLY | O_CREAT | O_TRUNC, 0600));
    VRAI(!posix_spawn_file_actions_adddup2(&a, 1, 2));
    VRAI(!posix_spawn_file_actions_addclose(&a, 0));
    VRAI(posix_spawn_file_actions_addclose(&a, -1) == EBADF);
    VRAI(!posix_spawn(&p, "/bin/sh", &a, 0, av, env)); VRAI(code_de(p) == 7);
    char b[64] = ""; int f = open("/tmp/spawn", O_RDONLY); read(f, b, sizeof b - 1); close(f);
    VRAI(!strcmp(b, "transmis\nerr\n"));
    VRAI(!posix_spawnp(&p, "sh", &a, 0, av, env)); VRAI(code_de(p) == 7);
    VRAI(!posix_spawn_file_actions_destroy(&a));
    /* erreurs rapportees au pere, sans fils a ramasser */
    VRAI(posix_spawn(&p, "/bin/absent", 0, 0, av, env) == ENOENT);
    VRAI(posix_spawnp(&p, "absent", 0, 0, av, env) == ENOENT);
    VRAI(waitpid(-1, 0, WNOHANG) == -1 && errno == ECHILD);
    unlink("/tmp/spawn");
}
static void s_spawnattr(void)
{
    posix_spawnattr_t at; short d; pid_t g, p; int pol; struct sched_param sp = { 0 }, lu; sigset_t m, l;
    VRAI(!posix_spawnattr_init(&at));
    VRAI(!posix_spawnattr_setflags(&at, POSIX_SPAWN_SETPGROUP | POSIX_SPAWN_SETSIGMASK | POSIX_SPAWN_SETSIGDEF));
    VRAI(!posix_spawnattr_getflags(&at, &d) && d == (POSIX_SPAWN_SETPGROUP | POSIX_SPAWN_SETSIGMASK | POSIX_SPAWN_SETSIGDEF));
    VRAI(!posix_spawnattr_setpgroup(&at, 0) && !posix_spawnattr_getpgroup(&at, &g) && g == 0);
    VRAI(!posix_spawnattr_setschedpolicy(&at, SCHED_RR) && !posix_spawnattr_getschedpolicy(&at, &pol) && pol == SCHED_RR);
    sp.sched_priority = 3;
    VRAI(!posix_spawnattr_setschedparam(&at, &sp) && !posix_spawnattr_getschedparam(&at, &lu) && lu.sched_priority == 3);
    sigemptyset(&m); sigaddset(&m, SIGUSR1);
    VRAI(!posix_spawnattr_setsigmask(&at, &m) && !posix_spawnattr_getsigmask(&at, &l) && l == m);
    sigemptyset(&m); sigaddset(&m, SIGUSR2);
    VRAI(!posix_spawnattr_setsigdefault(&at, &m) && !posix_spawnattr_getsigdefault(&at, &l) && l == m);
    /* le fils est chef de son groupe ; SIGUSR1 y est bloque ; SIGUSR2, ignore par le pere, le tue */
    signal(SIGUSR2, SIG_IGN);
    char *av[] = { "sh", "-c", "kill -10 $$; kill -12 $$; exit 3", 0 };
    VRAI(!posix_spawn(&p, "/bin/sh", 0, &at, av, environ));
    int st; VRAI(waitpid(-p, &st, 0) == p && WIFSIGNALED(st) && WTERMSIG(st) == SIGUSR2);
    signal(SIGUSR2, SIG_DFL);
    VRAI(!posix_spawnattr_destroy(&at));
}
static void s_conseils(void)
{
    void *p = 0, *q = 0;
    VRAI(!posix_memalign(&p, 4096, 100) && !((uintptr_t)p % 4096)); memset(p, 1, 100);
    VRAI(!posix_memalign(&q, 64, 5000) && !((uintptr_t)q % 64)); memset(q, 2, 5000);
    VRAI(((char *)p)[99] == 1); free(p); free(q);
    VRAI(posix_memalign(&p, 3, 8) == EINVAL);
    int f = open("/tmp/conseil", O_CREAT | O_TRUNC | O_RDWR, 0600); struct stat s;
    VRAI(!posix_fallocate(f, 10, 90)); VRAI(!fstat(f, &s) && s.st_size == 100);
    VRAI(posix_fallocate(f, 0, 0) == EINVAL); VRAI(!posix_fadvise(f, 0, 0, POSIX_FADV_SEQUENTIAL));
    VRAI(posix_fadvise(31, 0, 0, POSIX_FADV_NORMAL) == EBADF);
    void *m = mmap(0, 4096, PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    VRAI(!posix_madvise(m, 4096, POSIX_MADV_WILLNEED)); munmap(m, 4096);
    VRAI(posix_madvise(m, 4096, POSIX_MADV_NORMAL) == ENOMEM);
    close(f); unlink("/tmp/conseil");
}
