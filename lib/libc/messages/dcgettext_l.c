/* la locale ne porte aucune donnee : meme resultat que sans elle */
char *dcgettext_l(const char *d, const char *id, int cat, locale_t l) { (void)l; return dcgettext(d, id, cat); }
