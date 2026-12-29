/* _umtx_op, a la maniere de BSD : attentes sur un mot, mutex et semaphore dont
   le noyau n'intervient qu'en cas d'attente (sous-ensemble) */
#ifndef SYS_UMTX_H
#define SYS_UMTX_H

#define UMTX_OP_WAIT                2   /* tant que le mot long vaut val */
#define UMTX_OP_WAKE                3   /* reveiller au plus val attentes */
#define UMTX_OP_MUTEX_TRYLOCK       4
#define UMTX_OP_MUTEX_LOCK          5
#define UMTX_OP_MUTEX_UNLOCK        6
#define UMTX_OP_WAIT_UINT           11  /* tant que le mot de 32 bits vaut val */
#define UMTX_OP_WAIT_UINT_PRIVATE   15  /* les memes, dans un seul processus */
#define UMTX_OP_WAKE_PRIVATE        16
#define UMTX_OP_NWAKE_PRIVATE       21  /* obj : tableau de val adresses */
#define UMTX_OP_SEM2_WAIT           23
#define UMTX_OP_SEM2_WAKE           24

#define USYNC_PROCESS_SHARED    1
#define UMUTEX_UNOWNED          0u
#define UMUTEX_CONTESTED        0x80000000u     /* des fils attendent */
struct umutex { volatile unsigned int m_owner; unsigned int m_flags; };    /* m_owner : tid du proprietaire */
#define USEM_HAS_WAITERS        0x80000000u
#define USEM_MAX_COUNT          0x7fffffffu
struct _usem2 { volatile unsigned int _count; unsigned int _flags; };
#define UMTX_NWAKE_MAX          64

/* uaddr2 : delai relatif (struct timespec) des attentes, ou NULL ; uaddr n'est pas lu.
   Rend 0, ou -1 et errno. */
int _umtx_op(void *obj, int op, unsigned long val, void *uaddr, void *uaddr2);

/* les arguments, passes au noyau par leur adresse */
struct umtx_appel { void *obj; int op; unsigned long val; const void *delai; };
#endif
