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
