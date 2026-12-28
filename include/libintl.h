#ifndef LIBINTL_H
#define LIBINTL_H
#include <locale.h>
char *gettext(const char *);
char *dgettext(const char *, const char *);
char *dcgettext(const char *, const char *, int);
char *ngettext(const char *, const char *, unsigned long);
char *dngettext(const char *, const char *, const char *, unsigned long);
char *dcngettext(const char *, const char *, const char *, unsigned long, int);
char *textdomain(const char *);
char *bindtextdomain(const char *, const char *);
char *bind_textdomain_codeset(const char *, const char *);
char *gettext_l(const char *, locale_t);
char *dgettext_l(const char *, const char *, locale_t);
char *dcgettext_l(const char *, const char *, int, locale_t);
char *ngettext_l(const char *, const char *, unsigned long, locale_t);
char *dngettext_l(const char *, const char *, const char *, unsigned long, locale_t);
char *dcngettext_l(const char *, const char *, const char *, unsigned long, int, locale_t);
#endif
