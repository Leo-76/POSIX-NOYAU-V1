/* la locale ne porte aucune donnee : meme resultat que sans elle */
char *gettext_l(const char *id, locale_t l) { (void)l; return gettext(id); }
