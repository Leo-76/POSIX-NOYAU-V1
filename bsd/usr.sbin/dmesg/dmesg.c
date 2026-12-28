/* dmesg [-c] : les messages du noyau ; -c les efface ensuite (root) */
#include "libc.h"

int main(int ac, char **av)
{
    int efface = ac == 2 && !strcmp(av[1], "-c");
    if (ac > 1 && !efface) { dprintf(2, "usage: dmesg [-c]\n"); return 1; }
    static char t[8192];
    long n = syscall(SYS_msgbuf, (long)t, sizeof t, 0);
    if (n < 0) { perror("dmesg"); return 1; }
    if (fwrite(t, 1, n, stdout) != (size_t)n || fflush(stdout)) return 1;
    if (efface && syscall(SYS_msgbuf, 0L, 0L, 1) < 0) { perror("dmesg"); return 1; }
    return 0;
}
