/* options longues : getopt_long (usage BSD et GNU) */
#ifndef GETOPT_H
#define GETOPT_H
#include <libc.h>
#define no_argument 0
#define required_argument 1
#define optional_argument 2
struct option {
    const char *name;      /* sans les deux tirets */
    int has_arg;
    int *flag;             /* non nul : recoit val, et la fonction rend 0 */
    int val;
};
int getopt_long(int, char *const [], const char *, const struct option *, int *);
#endif
