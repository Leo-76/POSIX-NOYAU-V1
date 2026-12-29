/* Seconde partie de la mini libc : flux, temps, comptes, limites, sauts non locaux */
#ifndef POSIX_H
#define POSIX_H
typedef struct FILE FILE;
extern FILE *stdin, *stdout, *stderr;
typedef long fpos_t;
#define BUFSIZ 1024
#define FOPEN_MAX 20
#define FILENAME_MAX PATH_MAX
#define L_ctermid 16
#define L_cuserid 32
#define L_tmpnam 32
#define TMP_MAX 1000
#define _IOFBF 0
#define _IOLBF 1
#define _IONBF 2
#define STDIN_FILENO 0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2
FILE *fopen(const char *, const char *), *fdopen(int, const char *), *freopen(const char *, const char *, FILE *), *tmpfile(void);
int fclose(FILE *), fflush(FILE *), fileno(FILE *), feof(FILE *), ferror(FILE *); void clearerr(FILE *);
int setvbuf(FILE *, char *, int, size_t); void setbuf(FILE *, char *);
size_t fread(void *, size_t, size_t, FILE *), fwrite(const void *, size_t, size_t, FILE *);
int fgetc(FILE *), getc(FILE *), getchar(void), ungetc(int, FILE *), fputc(int, FILE *), putc(int, FILE *), fputs(const char *, FILE *);
char *fgets(char *, int, FILE *), *gets_(char *);
int fseek(FILE *, long, int), fgetpos(FILE *, fpos_t *), fsetpos(FILE *, const fpos_t *); long ftell(FILE *); void rewind(FILE *);
int fprintf(FILE *, const char *, ...), vfprintf(FILE *, const char *, va_list), vprintf(const char *, va_list);
int sprintf(char *, const char *, ...), vsprintf(char *, const char *, va_list);
int vsscanf(const char *, const char *, va_list);
int scanf(const char *, ...), fscanf(FILE *, const char *, ...), sscanf(const char *, const char *, ...);
int remove(const char *); char *tmpnam(char *);

char *strtok(char *, const char *), *strncpy(char *, const char *, size_t), *strncat(char *, const char *, size_t), *strpbrk(const char *, const char *);
size_t strspn(const char *, const char *), strcspn(const char *, const char *), strxfrm(char *, const char *, size_t);
int strcoll(const char *, const char *); void *memchr(const void *, int, size_t);
int islower(int), isupper(int), ispunct(int), isprint(int), isgraph(int), iscntrl(int), isxdigit(int), isblank(int), tolower(int), toupper(int);
unsigned long strtoul(const char *, char **, int); long atol(const char *);
int abs(int); long labs(long);
typedef struct { int quot, rem; } div_t; typedef struct { long quot, rem; } ldiv_t;
div_t div(int, int); ldiv_t ldiv(long, long);
void qsort(void *, size_t, size_t, int (*)(const void *, const void *));
void *bsearch(const void *, const void *, size_t, size_t, int (*)(const void *, const void *));
#define RAND_MAX 32767
int rand(void); void srand(unsigned); void abort(void) __attribute__((noreturn)); int system(const char *);
#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1

struct tm { int tm_sec, tm_min, tm_hour, tm_mday, tm_mon, tm_year, tm_wday, tm_yday, tm_isdst; };
struct tm *gmtime(const time_t *), *localtime(const time_t *); time_t mktime(struct tm *); time_t timegm(struct tm *);
double difftime(time_t, time_t); char *asctime(const struct tm *), *ctime(const time_t *); size_t strftime(char *, size_t, const char *, const struct tm *);
void tzset(void); extern char *tzname[2]; clock_t clock(void);
#define CLOCKS_PER_SEC 1000000L      /* valeur fixee par XSI */

struct passwd { char *pw_name, *pw_passwd; uid_t pw_uid; gid_t pw_gid; char *pw_gecos, *pw_dir, *pw_shell; };
struct group { char *gr_name, *gr_passwd; gid_t gr_gid; char **gr_mem; };
struct passwd *getpwnam(const char *), *getpwuid(uid_t), *getpwent(void); void setpwent(void), endpwent(void);
struct group *getgrnam(const char *), *getgrgid(gid_t), *getgrent(void); void setgrent(void), endgrent(void);
int getgroups(int, gid_t *), setgroups(size_t, const gid_t *);
int getgrouplist(const char *, gid_t, gid_t *, int *), initgroups(const char *, gid_t);
int setlogin(const char *);
char *getlogin(void), *cuserid(char *), *ctermid(char *), *ttyname(int);

int creat(const char *, mode_t), execl(const char *, const char *, ...), execle(const char *, const char *, ...);
typedef unsigned int speed_t;
enum { B0, B50 = 50, B75 = 75, B110 = 110, B134 = 134, B150 = 150, B200 = 200, B300 = 300, B600 = 600, B1200 = 1200,
       B1800 = 1800, B2400 = 2400, B4800 = 4800, B9600 = 9600, B19200 = 19200, B38400 = 38400, B115200 = 115200 };
speed_t cfgetispeed(const struct termios *), cfgetospeed(const struct termios *);
int cfsetispeed(struct termios *, speed_t), cfsetospeed(struct termios *, speed_t);
int tcflush(int, int), tcdrain(int), tcflow(int, int), tcsendbreak(int, int);

#define _POSIX_VERSION 199009L
#define _POSIX_JOB_CONTROL 1
#define _POSIX_SAVED_IDS 1
#define _POSIX_CHOWN_RESTRICTED 1
#define _POSIX_NO_TRUNC 1
enum { _SC_ARG_MAX, _SC_CHILD_MAX, _SC_CLK_TCK, _SC_NGROUPS_MAX, _SC_OPEN_MAX, _SC_STREAM_MAX, _SC_TZNAME_MAX, _SC_JOB_CONTROL, _SC_SAVED_IDS, _SC_VERSION };
enum { _PC_LINK_MAX, _PC_MAX_CANON, _PC_MAX_INPUT, _PC_NAME_MAX, _PC_PATH_MAX, _PC_PIPE_BUF, _PC_CHOWN_RESTRICTED, _PC_NO_TRUNC, _PC_VDISABLE };
long sysconf(int), pathconf(const char *, int), fpathconf(int, int);

#define LC_ALL 0
#define LC_COLLATE 1
#define LC_CTYPE 2
#define LC_MONETARY 3
#define LC_NUMERIC 4
#define LC_TIME 5
#define LC_MESSAGES 6
typedef struct __locale *locale_t;
#define LC_COLLATE_MASK (1 << LC_COLLATE)
#define LC_CTYPE_MASK (1 << LC_CTYPE)
#define LC_MONETARY_MASK (1 << LC_MONETARY)
#define LC_NUMERIC_MASK (1 << LC_NUMERIC)
#define LC_TIME_MASK (1 << LC_TIME)
#define LC_MESSAGES_MASK (1 << LC_MESSAGES)
#define LC_ALL_MASK (LC_COLLATE_MASK | LC_CTYPE_MASK | LC_MONETARY_MASK | LC_NUMERIC_MASK | LC_TIME_MASK | LC_MESSAGES_MASK)
#define LC_GLOBAL_LOCALE ((locale_t)-1)
locale_t newlocale(int, const char *, locale_t), duplocale(locale_t), uselocale(locale_t); void freelocale(locale_t); const char *getlocalename_l(int, locale_t);
int isalnum_l(int, locale_t), isalpha_l(int, locale_t), isblank_l(int, locale_t), iscntrl_l(int, locale_t), isdigit_l(int, locale_t);
int isgraph_l(int, locale_t), islower_l(int, locale_t), isprint_l(int, locale_t), ispunct_l(int, locale_t), isspace_l(int, locale_t);
int isupper_l(int, locale_t), isxdigit_l(int, locale_t), tolower_l(int, locale_t), toupper_l(int, locale_t);
int strcoll_l(const char *, const char *, locale_t); size_t strxfrm_l(char *, const char *, size_t, locale_t);
int strcasecmp_l(const char *, const char *, locale_t), strncasecmp_l(const char *, const char *, size_t, locale_t);
char *strerror_l(int, locale_t); size_t strftime_l(char *, size_t, const char *, const struct tm *, locale_t);
FILE *fmemopen(void *, size_t, const char *), *open_memstream(char **, size_t *);
ssize_t getline(char **, size_t *, FILE *), getdelim(char **, size_t *, int, FILE *);
struct lconv {
    char *decimal_point, *thousands_sep, *currency_symbol;
    char *grouping, *int_curr_symbol, *mon_decimal_point, *mon_thousands_sep, *mon_grouping, *positive_sign, *negative_sign;
    char int_frac_digits, frac_digits, p_cs_precedes, p_sep_by_space, n_cs_precedes, n_sep_by_space, p_sign_posn, n_sign_posn;
    char int_p_cs_precedes, int_p_sep_by_space, int_n_cs_precedes, int_n_sep_by_space, int_p_sign_posn, int_n_sign_posn;
};
size_t __mb_cur_max(void);
#define MB_CUR_MAX __mb_cur_max()
char *setlocale(int, const char *); struct lconv *localeconv(void);

typedef u64 jmp_buf[8];
typedef struct { jmp_buf j; int a_masque; sigset_t masque; } sigjmp_buf[1];
int setjmp(jmp_buf) __attribute__((returns_twice)); void longjmp(jmp_buf, int) __attribute__((noreturn));
void __garde_masque(sigjmp_buf, int); void siglongjmp(sigjmp_buf, int) __attribute__((noreturn));
#define sigsetjmp(e, s) (__garde_masque((e), (s)), setjmp((e)->j))

#define assert(c) ((c) ? (void)0 : (dprintf(2, "%s:%d : assert(%s)\n", __FILE__, __LINE__, #c), abort()))
/* options, popen, descripteurs */
extern char *optarg;
extern int optind, opterr, optopt;
int getopt(int, char *const [], const char *);
FILE *popen(const char *, const char *);
int pclose(FILE *);
int pipe2(int [2], int), dup3(int, int, int), truncate(const char *, off_t), gethostname(char *, size_t), getlogin_r(char *, size_t);
/* chaines et nombres */
char *strtok_r(char *, const char *, char **), *strptime(const char *, const char *, struct tm *);
size_t strlcpy(char *, const char *, size_t), strlcat(char *, const char *, size_t);
long long strtoll(const char *, char **, int), atoll(const char *), llabs(long long);
unsigned long long strtoull(const char *, char **, int);
typedef struct { long long quot, rem; } lldiv_t;
lldiv_t lldiv(long long, long long);
int asprintf(char **, const char *, ...), vasprintf(char **, const char *, __builtin_va_list);
/* formes reentrantes */
struct tm *gmtime_r(const time_t *, struct tm *), *localtime_r(const time_t *, struct tm *);
char *asctime_r(const struct tm *, char *), *ctime_r(const time_t *, char *);
int getpwnam_r(const char *, struct passwd *, char *, size_t, struct passwd **), getpwuid_r(uid_t, struct passwd *, char *, size_t, struct passwd **);
int getgrnam_r(const char *, struct group *, char *, size_t, struct group **), getgrgid_r(gid_t, struct group *, char *, size_t, struct group **);
#endif
