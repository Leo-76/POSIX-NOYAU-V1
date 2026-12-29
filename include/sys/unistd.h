/* ajouts BSD autour des processus et des descripteurs : rfork, close_range,
   closefrom, issetugid */
#ifndef SYS_UNISTD_BSD_H
#define SYS_UNISTD_BSD_H

#define RFFDG       (1 << 2)    /* le fils recoit une copie des descripteurs */
#define RFPROC      (1 << 4)    /* creer un processus */
#define RFNOWAIT    (1 << 6)    /* le fils est detache du pere */
#define RFCFDG      (1 << 12)   /* table de descripteurs vide */

#define CLOSE_RANGE_CLOEXEC (1 << 2)    /* marquer FD_CLOEXEC au lieu de fermer */

int rfork(int flags);
int close_range(unsigned int lowfd, unsigned int highfd, int flags);
void closefrom(int lowfd);
int issetugid(void);
#endif
