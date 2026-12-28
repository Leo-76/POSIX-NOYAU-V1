/* la locale ne porte aucune donnee : meme resultat que sans elle */
char *dngettext_l(const char *d, const char *id, const char *id2, unsigned long n, locale_t l) { (void)l; return dngettext(d, id, id2, n); }
