locale_t uselocale(locale_t l)
{
    pthread_once(&cle_une, cree_cle);
    locale_t avant = pthread_getspecific(cle_locale);
    if (l) pthread_setspecific(cle_locale, l == LC_GLOBAL_LOCALE ? NULL : l);
    return avant ? avant : LC_GLOBAL_LOCALE;
}
