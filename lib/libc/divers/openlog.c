/* ---------- journal : une ligne par message dans /var/log/messages, sinon sur la console ---------- */
static const char *nom_journal; static int options_journal, origine = LOG_USER, masque = 0xff;
void openlog(const char *nom, int options, int f) { nom_journal = nom; options_journal = options; if (f) origine = f; }
