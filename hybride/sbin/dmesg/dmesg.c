/* dmesg : Affiche les derniers messages du noyau. */
#include "u.h"

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    static char t[4096];
    long n = journal(t, sizeof t);
    if (n < 0) return 1;
    return ecrit(1, t, n) != n;
}
