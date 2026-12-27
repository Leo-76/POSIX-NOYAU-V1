%{
int mots, lignes;
%}
MOT [a-zA-Z]+
%%
{MOT}       mots++;
\n          lignes++;
.           ;
%%
int main(void)
{
    yylex();
    printf("%d %d\n", mots, lignes);
    return 0;
}
