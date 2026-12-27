%{
#include <stdio.h>
#include <stdlib.h>
int yylex(void);
int yyerror(const char *);
%}
%token NOMBRE FIN
%left '+' '-'
%left '*' '/'
%right UMOINS
%%
liste : /* vide */
      | liste expr FIN          { printf("= %d\n", $2); }
      | liste error FIN         { printf("ligne rejetee\n"); yyerrok; }
      ;
expr  : NOMBRE
      | expr '+' expr           { $$ = $1 + $3; }
      | expr '-' expr           { $$ = $1 - $3; }
      | expr '*' expr           { $$ = $1 * $3; }
      | expr '/' expr           { $$ = $3 ? $1 / $3 : 0; }
      | '-' expr %prec UMOINS   { $$ = -$2; }
      | '(' expr ')'            { $$ = $2; }
      ;
