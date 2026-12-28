/* la locale ne porte aucune donnee : meme resultat que sans elle */
char *dgettext_l(const char *d, const char *id, locale_t l) { (void)l; return dgettext(d, id); }
