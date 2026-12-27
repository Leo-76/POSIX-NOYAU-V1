/* ---------- locales : seules C et POSIX existent, un locale_t ne porte donc aucune donnee ---------- */
struct __locale { int masque; };
static struct __locale locale_globale;
static pthread_key_t cle_locale; static pthread_once_t cle_une = PTHREAD_ONCE_INIT;
static void cree_cle(void) { pthread_key_create(&cle_locale, NULL); }
locale_t newlocale(int masque, const char *nom, locale_t base)
{
    if (masque & ~LC_ALL_MASK || !nom) { errno = EINVAL; return (locale_t)0; }
    if (*nom && strcmp(nom, "C") && strcmp(nom, "POSIX")) { errno = ENOENT; return (locale_t)0; }
    if (base && base != LC_GLOBAL_LOCALE) return base;
    locale_t l = malloc(sizeof *l);
    if (!l) { errno = ENOMEM; return l; }
    l->masque = masque;
    return l;
}
