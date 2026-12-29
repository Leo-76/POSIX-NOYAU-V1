/* messages d'erreur precedes du nom du programme (usage BSD) */
#ifndef ERR_H
#define ERR_H
#include <libc.h>
void warn(const char *, ...) __attribute__((format(printf, 1, 2)));
void warnx(const char *, ...) __attribute__((format(printf, 1, 2)));
void err(int, const char *, ...) __attribute__((noreturn, format(printf, 2, 3)));
void errx(int, const char *, ...) __attribute__((noreturn, format(printf, 2, 3)));
void vwarn(const char *, va_list), vwarnx(const char *, va_list);
void verr(int, const char *, va_list) __attribute__((noreturn));
void verrx(int, const char *, va_list) __attribute__((noreturn));
#endif
