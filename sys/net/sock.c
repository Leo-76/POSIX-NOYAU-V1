/* Prises : AF_UNIX et boucle locale AF_INET (127.0.0.0/8). Il n'y a pas de pile de protocoles :
 * les octets passent d'une file de reception a l'autre dans le noyau. */
#include "k.h"
#include "sock/sock_ferme.c"
#include "sock/connecte.c"
#include "sock/emet.c"
#include "sock/recoit.c"
#include "sock/sock_lit.c"
#include "sock/sock_ecrit.c"
#include "sock/sock_poll.c"
#include "sock/option_pose.c"
#include "sock/option_lit.c"
#include "sock/sur_prise.c"
#include "sock/sock_appel.c"
