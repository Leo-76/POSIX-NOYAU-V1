/* wc : Compte les lignes, les mots et les octets de l'entree standard. */
#include "u.h"

int main(int ac, char **av)
{
    (void)ac; (void)av;
    char t[512];
    long n, lignes = 0, mots = 0, octets = 0;
    int dedans = 0;
    while ((n = lit(0, t, sizeof t)) > 0)
        for (long i = 0; i < n; i++, octets++) {
            lignes += t[i] == '\n';
            if (isspace(t[i])) dedans = 0; else if (!dedans) dedans = 1, mots++;
        }
    printf("%ld %ld %ld\n", lignes, mots, octets);
    return 0;
}
