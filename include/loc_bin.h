/* Locale compilee par localedef et lue par setlocale :
   l'en-tete, puis ncar caracteres tries par code, puis nchaines octets "mot\0valeur\0...".
   Dans une valeur en liste (jours, mois...), les elements sont separes par LOC_SEP. */
#ifndef LOC_BIN_H
#define LOC_BIN_H
#define LOC_MAGIE "LOC1"
#define LOC_DOSSIER "/usr/share/locale"
#define LOC_SEP '\x1f'
#define LOC_NIVEAUX 3
enum { LOC_UPPER = 1, LOC_LOWER = 2, LOC_ALPHA = 4, LOC_DIGIT = 8, LOC_SPACE = 16, LOC_CNTRL = 32, LOC_PUNCT = 64,
       LOC_GRAPH = 128, LOC_PRINT = 256, LOC_XDIGIT = 512, LOC_BLANK = 1024, LOC_ALNUM = 2048 };
struct loc_entete { char magie[4]; unsigned mbmax, ncar, niveaux, indefini, nchaines; };
struct loc_car { unsigned code, classes, majuscule, minuscule, poids[LOC_NIVEAUX]; };
struct locale_chargee { struct loc_entete e; const struct loc_car *car; const char *chaines; char nom[64]; };

extern const struct locale_chargee *__loc_cat[7];      /* par categorie LC_* ; NULL : locale POSIX */
extern char __radix;                                    /* separateur decimal de LC_NUMERIC */
const struct loc_car *__loc_car(int categorie, unsigned code);
int __loc_est(unsigned code, unsigned classe);
const char *__loc_mot(int categorie, const char *mot);  /* NULL : valeur de la locale POSIX */
const char *__loc_element(int categorie, const char *mot, int rang, const char *defaut);
int __loc_utf8(void);
#endif
