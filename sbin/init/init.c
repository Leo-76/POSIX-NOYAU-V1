/* init (pid 1) : ouvre la console, relance le shell, recueille les orphelins */
#include <libc.h>
#include <utmpx.h>
int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    open("/dev/console", O_RDWR); dup(0); dup(0);
    int fd = open("/etc/motd", O_RDONLY); char t[256]; ssize_t n = read(fd, t, sizeof t); write(1, t, n); close(fd);
    setenv("TERM", "noyau", 1);
    if (!fork()) { execl("/bin/cron", "cron", (char *)0); _exit(127); }     /* at et crontab */
    for (;;) {
        pid_t sh = fork();
        if (sh == 0) {
            setsid(); tcsetpgrp(0, getpgrp());
            struct utmpx u = { .ut_type = USER_PROCESS, .ut_pid = getpid(), .ut_line = "console", .ut_id = "co", .ut_user = "root" };
            u.ut_tv.tv_sec = time(NULL);
            pututxline(&u);                    /* la session de la console, pour who et users */
            execlp("sh", "sh", (char *)0);
            perror("init: sh"); _exit(127);
        }
        int st; pid_t p;
        while ((p = wait(&st)) != sh && p > 0) { }
        printf("[init] shell termine (%d), relance\n", WIFEXITED(st) ? WEXITSTATUS(st) : 128 + WTERMSIG(st));
    }
}
