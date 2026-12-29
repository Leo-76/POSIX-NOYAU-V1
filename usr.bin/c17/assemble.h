/* l'assembleur de as(1), pour l'assembleur en ligne de c17 */
typedef struct { long ou, ajout; int type; const char *nom; } RelocAsm;
/* assemble le texte (lignes separees par des fins de ligne ou des ";") ; une erreur arrete le programme */
void assemble_texte(const char *texte, unsigned char **code, long *taille, RelocAsm **relocs, int *nrelocs);
