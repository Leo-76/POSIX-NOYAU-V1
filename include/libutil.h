/* libutil (-l util) : sous-ensemble ecrit pour ce systeme, sur le modele de l'interface BSD */
#ifndef LIBUTIL_H
#define LIBUTIL_H
#include <libc.h>

/* tailles lisibles : drapeaux de humanize_number */
#define HN_DECIMAL 0x01          /* un chiffre apres la virgule sous 10 */
#define HN_NOSPACE 0x02
#define HN_B 0x04                /* "B" quand il n'y a pas de prefixe */
#define HN_DIVISOR_1000 0x08     /* puissances de 1000 ; kilo s'ecrit "k" */
#define HN_IEC_PREFIXES 0x10     /* Ki, Mi... ; refuse avec HN_DIVISOR_1000 */
/* valeurs de l'argument echelle : 0 (unite) a 6 (exa), ou */
#define HN_GETSCALE 0x10         /* rend l'echelle automatique sans rien ecrire */
#define HN_AUTOSCALE 0x20        /* la plus petite echelle qui tient dans le tampon */
int humanize_number(char *, size_t, int64_t, const char *, int, int);
/* "4k", "2MB" : multiples de 1024 ; 0, ou -1 avec errno (EINVAL, ERANGE) */
int expand_number(const char *, uint64_t *);

/* fichier d'identifiant de processus, verrouille par fcntl */
struct pidfh;
struct pidfh *pidfile_open(const char *, mode_t, pid_t *);
int pidfile_write(struct pidfh *);
int pidfile_close(struct pidfh *);
int pidfile_remove(struct pidfh *);
int pidfile_fileno(const struct pidfh *);

/* pseudo-terminaux */
int openpty(int *, int *, char *, const struct termios *, const struct winsize *);
pid_t forkpty(int *, char *, const struct termios *, const struct winsize *);
int login_tty(int);

/* lignes logiques : delim = { echappement, continuation, commentaire } ; NULL = "\\\\#" */
#define FPARSELN_UNESCESC 0x01
#define FPARSELN_UNESCCONT 0x02
#define FPARSELN_UNESCCOMM 0x04
#define FPARSELN_UNESCREST 0x08
#define FPARSELN_UNESCALL 0x0f
char *fparseln(FILE *, size_t *, size_t *, const char [3], int);
#endif
