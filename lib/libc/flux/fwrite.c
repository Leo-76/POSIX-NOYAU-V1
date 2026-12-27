static size_t ecrit_flux(const void *s, size_t t, size_t nb, FILE *f);
size_t fwrite(const void *s, size_t t, size_t nb, FILE *f) { prend_flux(); size_t r = ecrit_flux(s, t, nb, f); lache_flux(); return r; }
