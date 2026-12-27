int regexec(const regex_t *r, const char *s, size_t n, regmatch_t *m, int eflags)
{
    struct etat e = { s, r->__drapeaux, eflags, 0 };
    for (const char *p = s;; p++) {
        for (int i = 0; i < 10; i++) e.g[i] = (regmatch_t){ -1, -1 };
        const char *f = essaie(&e, r->__noeuds, p, NULL);
        if (f) {
            if (!(r->__drapeaux & REG_NOSUB)) for (size_t i = 0; i < n; i++) m[i] = i == 0 ? (regmatch_t){ p - s, f - s } : i < 10 ? e.g[i] : (regmatch_t){ -1, -1 };
            return 0;
        }
        if (!*p) return REG_NOMATCH;
    }
}
