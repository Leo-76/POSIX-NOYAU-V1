/* ---------- catalogues : aucun ---------- */
nl_catd catopen(const char *n, int f) { (void)n; (void)f; errno = ENOENT; return (nl_catd)-1; }
