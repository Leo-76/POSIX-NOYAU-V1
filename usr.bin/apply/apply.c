/* apply [-nombre] commande argument... : lance la commande une fois par groupe d'arguments (un par
   defaut). Dans la commande, %1 a %9 placent les arguments ; sans %, ils sont ajoutes a la fin.
   -0 lance la commande une fois par argument sans le lui passer. Code : le dernier echec. */
#include <libc.h>
#include <sys/wait.h>

static char ligne[8192];
static size_t lg;

static void ajoute(const char *s, size_t n)
{
    if (lg + n >= sizeof ligne) { dprintf(2, "apply: commande trop longue\n"); exit(2); }
    memcpy(ligne + lg, s, n);
    lg += n;
}
/* un argument reste un seul mot, quoi qu'il contienne */
static void quote(const char *s)
{
    ajoute("'", 1);
    for (; *s; s++) if (*s == '\'') ajoute("'\\''", 4); else ajoute(s, 1);
    ajoute("'", 1);
}

int main(int ac, char **av)
{
    int i = 1, par = 1, plus_grand = 0;
    if (i < ac && av[i][0] == '-' && isdigit((unsigned char)av[i][1])) par = atoi(av[i++] + 1);
    if (i >= ac) { dprintf(2, "usage: apply [-nombre] commande argument...\n"); return 2; }
    const char *cmd = av[i++];
    for (const char *p = cmd; *p; p++)
        if (*p == '%' && p[1] >= '1' && p[1] <= '9' && p[1] - '0' > plus_grand) plus_grand = p[1] - '0';
    if (plus_grand) par = plus_grand;
    int groupe = par ? par : 1, rendu = 0;
    for (; i < ac; i += groupe) {
        if (i + groupe > ac) { dprintf(2, "apply: il manque des arguments\n"); return 1; }
        lg = 0;
        for (const char *p = cmd; *p; p++)
            if (plus_grand && *p == '%' && p[1] >= '1' && p[1] <= '9') quote(av[i + *++p - '1']);
            else ajoute(p, 1);
        for (int k = 0; !plus_grand && k < par; k++) { ajoute(" ", 1); quote(av[i + k]); }
        ligne[lg] = 0;
        int s = system(ligne);
        if (s) rendu = WIFEXITED(s) ? WEXITSTATUS(s) : 1;
    }
    return rendu;
}
