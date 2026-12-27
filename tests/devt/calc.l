%{
#include <stdlib.h>
#include "y.tab.h"
%}
%%
[0-9]+      { yylval = atoi(yytext); return NOMBRE; }
[ \t]+      ;
\n          return FIN;
.           return yytext[0];
