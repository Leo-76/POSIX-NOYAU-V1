/* libl : programme principal d'un analyseur de lex */
int yylex(void);
int main(void) { while (yylex()) { } return 0; }
