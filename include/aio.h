/* Entrees-sorties asynchrones POSIX : un fil de travail traite les demandes dans l'ordre */
#ifndef AIO_H
#define AIO_H
#include "libc.h"
struct aiocb {
    int aio_fildes, aio_lio_opcode, aio_reqprio;
    volatile void *aio_buf; size_t aio_nbytes; off_t aio_offset;
    struct sigevent aio_sigevent;
    /* etat interne */
    volatile u32 __erreur; ssize_t __resultat; u32 __magie;   /* demande soumise, resultat pas encore repris */
};
enum { LIO_READ, LIO_WRITE, LIO_NOP };
#define LIO_READ LIO_READ
#define LIO_WRITE LIO_WRITE
#define LIO_NOP LIO_NOP
enum { LIO_WAIT, LIO_NOWAIT };
enum { AIO_CANCELED, AIO_NOTCANCELED, AIO_ALLDONE };
#define AIO_LISTIO_MAX 64
#define AIO_MAX 256
#define AIO_PRIO_DELTA_MAX 0
int aio_read(struct aiocb *), aio_write(struct aiocb *), aio_fsync(int, struct aiocb *);
int aio_error(const struct aiocb *); ssize_t aio_return(struct aiocb *);
int aio_cancel(int, struct aiocb *), aio_suspend(const struct aiocb *const [], int, const struct timespec *);
int lio_listio(int, struct aiocb *const [], int, struct sigevent *);
#endif
