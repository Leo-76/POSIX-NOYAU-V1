/* liby : message d'erreur par defaut */
#include <libc.h>
#include <posix.h>
int yyerror(const char *message) { fprintf(stderr, "%s\n", message); return 0; }
