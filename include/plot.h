/* Trace a la maniere de la V7 : des ordres d'une lettre suivis d'entiers de 16 bits, sur la sortie.
   La commande plot les dessine sur l'ecran texte. */
#ifndef PLOT_H
#define PLOT_H
/* move et erase existent deja dans curses : les noms sont prefixes */
#define erase pl_erase
#define move pl_move
void openpl(void);
void closepl(void);
void erase(void);
void space(int x0, int y0, int x1, int y1);
void move(int x, int y);
void cont(int x, int y);
void line(int x0, int y0, int x1, int y1);
void point(int x, int y);
void circle(int x, int y, int rayon);
void label(const char *);
#endif
