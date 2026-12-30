/* ps : Liste les processus. */
#include "u.h"

int main(int ac, char **av)
{
    (void)ac; (void)av;
    static const char *const etats[] = { "dort", "pret", "arrete", "zombie" };
    printf("PID PERE GRP ETAT     TICS NOM\n");
    struct proc_sys p;
    for (int i = 1; i < 32; i++)
        if (proc_info(i, &p) == 1) printf("%3d %4d %3d %-6s %6lu %s\n", p.pid, p.pere, p.groupe, etats[p.etat & 3], p.tics, p.nom);
    return 0;
}
