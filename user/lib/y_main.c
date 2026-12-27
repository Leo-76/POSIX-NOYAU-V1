/* liby : programme principal d'un analyseur de yacc */
#include <locale.h>
int yyparse(void);
int main(void) { setlocale(LC_ALL, ""); return yyparse(); }
