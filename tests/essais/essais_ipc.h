/* ---------- semaphores, files de messages, aio ---------- */
#include <semaphore.h>
#include <mqueue.h>
#include <aio.h>
static void i_semaphores(void)
{
    sem_unlink("/s1");
    sem_t *s = sem_open("/s1", O_CREAT | O_EXCL, 0600, 0); VRAI(s != SEM_FAILED);
    pid_t p = fork();
    if (!p) { sem_t *t = sem_open("/s1", 0); usleep(20000); sem_post(t); _exit(0); }
    VRAI(!sem_wait(s)); waitpid(p, 0, 0);
    ERREUR(sem_trywait(s), EAGAIN);
    struct timespec e; clock_gettime(CLOCK_REALTIME, &e); e.tv_nsec += 20000000; if (e.tv_nsec >= 1000000000) e.tv_sec++, e.tv_nsec -= 1000000000;
    ERREUR(sem_timedwait(s, &e), ETIMEDOUT);
    sem_post(s); int v; sem_getvalue(s, &v); VRAI(v == 1);
    /* un signal pendant l'attente : reprise avec SA_RESTART, EINTR sans */
    VRAI(!sem_trywait(s));                                     /* a zero : sem_wait va attendre */
    for (int k = 0; k < 2; k++) {
        pose(SIGUSR1, note, k ? 0 : SA_RESTART); recus = 0;
        p = fork();
        if (!p) { usleep(20000); kill(getppid(), SIGUSR1); usleep(20000); sem_post(s); _exit(0); }
        if (k) { ERREUR(sem_wait(s), EINTR); VRAI(!sem_wait(s)); }
        else VRAI(!sem_wait(s));
        VRAI(recus == 1); waitpid(p, 0, 0);
    }
    VRAI(!sem_close(s) && !sem_unlink("/s1"));
}
static void i_messages(void)
{
    mq_unlink("/q1");
    struct mq_attr a = { 0, 4, 64, 0 };
    mqd_t q = mq_open("/q1", O_CREAT | O_RDWR, 0600, &a); VRAI(q >= 0);
    pose(SIGUSR1, note, 0); recus = 0;
    struct sigevent ev = { SIGEV_SIGNAL, SIGUSR1, { 0 } };
    VRAI(!mq_notify(q, &ev));
    pid_t p = fork();
    if (!p) { mq_send(q, "bas", 4, 1); mq_send(q, "haut", 5, 9); mq_send(q, "bas2", 5, 1); _exit(0); }
    waitpid(p, 0, 0); VRAI(recus == 1);
    char b[64]; unsigned prio;
    VRAI(mq_receive(q, b, 64, &prio) == 5 && prio == 9 && !strcmp(b, "haut"));
    VRAI(mq_receive(q, b, 64, 0) == 4 && !strcmp(b, "bas"));
    VRAI(mq_receive(q, b, 64, 0) == 5 && !strcmp(b, "bas2"));
    ERREUR(mq_receive(q, b, 10, 0), EMSGSIZE);
    a.mq_flags = O_NONBLOCK; mq_setattr(q, &a, 0); ERREUR(mq_receive(q, b, 64, 0), EAGAIN);
    VRAI(!mq_close(q) && !mq_unlink("/q1")); ERREUR(mq_close(q), EBADF);
}
static void i_aio(void)
{
    int f = open("/tmp/aio", O_RDWR | O_CREAT | O_TRUNC, 0600);
    struct aiocb e = { 0 }, l = { 0 };
    e.aio_fildes = f; e.aio_buf = "0123456789"; e.aio_nbytes = 10;
    VRAI(!aio_write(&e));
    const struct aiocb *t[1] = { &e };
    VRAI(!aio_suspend(t, 1, 0)); VRAI(aio_error(&e) == 0 && aio_return(&e) == 10);
    char b[8] = "";
    l.aio_fildes = f; l.aio_buf = b; l.aio_nbytes = 4; l.aio_offset = 3; l.aio_lio_opcode = LIO_READ;
    struct aiocb *ls[1] = { &l };
    VRAI(!lio_listio(LIO_WAIT, ls, 1, 0)); VRAI(aio_return(&l) == 4 && !memcmp(b, "3456", 4));
    VRAI(lseek(f, 0, SEEK_CUR) == 0);
    VRAI(aio_cancel(f, 0) == AIO_ALLDONE);
    close(f); unlink("/tmp/aio");
}
#include <wchar.h>
#include <nl_types.h>
#include <fmtmsg.h>
#include <ulimit.h>
static void i_larges(void)
{
    wchar_t w[32], *r;
    VRAI(mbrtowc(w, "z", 1, 0) == 1 && w[0] == 'z' && btowc(EOF) == WEOF && wctob(L'a') == 'a');
    const char *src = "un deux"; VRAI(mbsrtowcs(w, &src, 32, 0) == 7 && !src);
    VRAI(wcslen(w) == 7 && wcsstr(w, L"deux") == w + 3 && wcschr(w, L'd') == w + 3 && wcsrchr(w, L'u') == w + 5);
    VRAI(!wcscmp(wcstok(w, L" ", &r), L"un") && !wcscmp(wcstok(0, L" ", &r), L"deux") && !wcstok(0, L" ", &r));
    wchar_t *f; VRAI(wcstol(L"  -12x", &f, 10) == -12 && *f == L'x' && wcstoul(L"ff", 0, 16) == 255);
    VRAI(iswalpha(L'a') && !iswalpha(L'1') && towupper(L'a') == L'A' && iswctype(L' ', wctype("space")) && towctrans(L'A', wctrans("tolower")) == L'a');
    wcsncpy(w, L"abc", 6); VRAI(!w[5] && wcswidth(w, 6) == 3);
    VRAI(catopen("x", 0) == (nl_catd)-1 && !strcmp(catgets((nl_catd)-1, NL_SETD, 1, "defaut"), "defaut"));
    FILE *cs = fopen("/tmp/cat.src", "w");
    VRAI(cs); fputs("$set 3\n7 sept\n", cs); fclose(cs);
    VRAI(!system("gencat /tmp/cat.bin /tmp/cat.src"));
    nl_catd cd = catopen("/tmp/cat.bin", 0);
    VRAI(cd != (nl_catd)-1 && !strcmp(catgets(cd, 3, 7, "non"), "sept") && !strcmp(catgets(cd, 3, 8, "non"), "non") && errno == ENOMSG);
    VRAI(!catclose(cd));
    unlink("/tmp/cat.src"); unlink("/tmp/cat.bin");
    VRAI(fmtmsg(MM_PRINT, "a:b", MM_INFO, "essai", "rien", "a:b:1") == MM_OK);
    VRAI(ulimit(UL_GETFSIZE) == 131072);
    struct tm t = { .tm_year = 126, .tm_mon = 11, .tm_mday = 31, .tm_wday = 4, .tm_yday = 364, .tm_hour = 13, .tm_min = 5 };
    char h[80];
    VRAI(strftime(h, sizeof h, "%C %EC %Od %D %F %h %u %r %R %T %G-%V %g", &t));
    VRAI(!strcmp(h, "20 20 31 12/31/26 2026-12-31 Dec 4 01:05:00 PM 13:05 13:05:00 2026-53 26"));
    t = (struct tm){ .tm_year = 127, .tm_mon = 0, .tm_mday = 3, .tm_wday = 0, .tm_yday = 2 };
    VRAI(strftime(h, sizeof h, "%G %V %u", &t) && !strcmp(h, "2026 53 7"));
}
