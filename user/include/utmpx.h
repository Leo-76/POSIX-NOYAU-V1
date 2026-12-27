/* comptes ouverts, dans /var/run/utmpx ; les programmes d'ouverture de session n'y ecrivent pas encore */
#ifndef UTMPX_H
#define UTMPX_H
#include "libc.h"
struct utmpx { short ut_type; pid_t ut_pid; char ut_line[32], ut_id[4], ut_user[32]; struct timeval ut_tv; };
enum { EMPTY, BOOT_TIME = 2, NEW_TIME, OLD_TIME, INIT_PROCESS, LOGIN_PROCESS, USER_PROCESS, DEAD_PROCESS };
void setutxent(void), endutxent(void);
struct utmpx *getutxent(void), *getutxid(const struct utmpx *), *getutxline(const struct utmpx *), *pututxline(const struct utmpx *);
#endif
