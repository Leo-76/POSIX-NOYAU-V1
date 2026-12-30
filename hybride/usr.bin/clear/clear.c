/* clear : Efface l'ecran. */
#include "u.h"

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    printf("\033[H\033[2J");
    return 0;
}
