/* pgrep [-ilnovx] [-d sep] [-g groupe] [-P pere] [-s session] [-u utilisateur] motif : numeros des processus */
#include "../pgrep_pkill.h"

int main(int ac, char **av) { return chercher(ac, av, 0); }
