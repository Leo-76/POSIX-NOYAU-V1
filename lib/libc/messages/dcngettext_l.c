/* la locale ne porte aucune donnee : meme resultat que sans elle */
char *dcngettext_l(const char *d, const char *id, const char *id2, unsigned long n, int cat, locale_t l) { (void)l; return dcngettext(d, id, id2, n, cat); }
