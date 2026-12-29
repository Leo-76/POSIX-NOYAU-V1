/* pkill [-signal] [-inovx] [-g groupe] [-P pere] [-s session] [-u utilisateur] motif : signal aux processus */
#include "../pgrep_pkill.h"

int main(int ac, char **av) { return chercher(ac, av, 1); }
