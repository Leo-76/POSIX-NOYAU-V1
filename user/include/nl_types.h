/* catalogues de messages : aucun n'est pris en charge, catgets rend le texte par defaut */
#ifndef NL_TYPES_H
#define NL_TYPES_H
typedef long nl_catd;
typedef int nl_item;
#define NL_SETD 1
#define NL_CAT_LOCALE 1
nl_catd catopen(const char *, int);
char *catgets(nl_catd, int, int, const char *);
int catclose(nl_catd);
#endif
