/* la locale ne porte aucune donnee : meme resultat que sans elle */
char *ngettext_l(const char *id, const char *id2, unsigned long n, locale_t l) { (void)l; return ngettext(id, id2, n); }
