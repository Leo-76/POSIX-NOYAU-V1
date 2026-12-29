/* sysctlbyname, a la maniere de BSD : les valeurs du noyau designees par nom.
   Un nombre est rendu en int ou en long selon *oldlenp, un texte avec son zero
   final. La liste des noms est dans sys/bsd/README. */
#ifndef SYS_SYSCTL_H
#define SYS_SYSCTL_H
#include "../libc.h"
int sysctlbyname(const char *name, void *oldp, size_t *oldlenp, const void *newp, size_t newlen);
#endif
