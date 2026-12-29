/* nologin : le shell des comptes fermes ; previent et refuse, quels que soient les arguments */
#include "libc.h"

int main(void)
{
    puts("Ce compte n'est pas disponible.");
    return 1;
}
