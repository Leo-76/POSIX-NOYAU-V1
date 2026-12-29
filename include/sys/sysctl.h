/* sysctl, sysctlbyname et sysctlnametomib, a la maniere de BSD et de Darwin ;
   non compatible binaire. Les nombres sont rendus sur 4 ou 8 octets selon
   *oldlenp, les textes avec leur zero final. */
#ifndef SYS_SYSCTL_H
#define SYS_SYSCTL_H
#include <stddef.h>
#include "../libc.h"

#define CTL_KERN 1
#define CTL_VM 2
#define CTL_HW 6
#define CTL_MACHDEP 7
#define CTL_VFS 3
#define CTL_MAXNAME 2

#define KERN_OSTYPE 1
#define KERN_OSRELEASE 2
#define KERN_VERSION 4
#define KERN_MAXVNODES 5
#define KERN_MAXPROC 6
#define KERN_ARGMAX 8
#define KERN_HOSTNAME 10
#define KERN_NGROUPS 18
#define KERN_BOOTTIME 21
#define KERN_DOMAINNAME 22
#define HW_MACHINE 1
#define HW_NCPU 3
#define HW_BYTEORDER 4
#define HW_PHYSMEM 5
#define HW_PAGESIZE 7
#define HW_MEMSIZE 24

/* operation de l'appel des noms ajoutes */
int sysctl(const int *name, unsigned int namelen, void *oldp, size_t *oldlenp, const void *newp, size_t newlen);
int sysctlbyname(const char *name, void *oldp, size_t *oldlenp, const void *newp, size_t newlen);
int sysctlnametomib(const char *name, int *mibp, size_t *sizep);
#endif
