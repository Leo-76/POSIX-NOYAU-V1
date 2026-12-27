static void echange(char *a, char *b, size_t n) { while (n--) { char t = *a; *a++ = *b; *b++ = t; } }
/* tri par tas */
void qsort(void *v, size_t n, size_t t, int (*cmp)(const void *, const void *))
{
    char *b = v;
    for (size_t debut = n / 2, fin = n; fin > 1;) {
        if (debut) debut--; else echange(b, b + --fin * t, t);
        for (size_t r = debut, f; (f = 2 * r + 1) < fin; r = f) {
            if (f + 1 < fin && cmp(b + f * t, b + (f + 1) * t) < 0) f++;
            if (cmp(b + r * t, b + f * t) >= 0) break;
            echange(b + r * t, b + f * t, t);
        }
    }
}
