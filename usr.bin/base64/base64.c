/* base64 [-d] [fichier] : code ou decode */
#include <libc.h>
#include <codec.h>

#define LARGEUR 76              /* colonnes du texte code */

static char *tout(FILE *f, size_t *n)
{
    size_t cap = 4096;
    char *t = malloc(cap);
    *n = 0;
    while (t) {
        *n += fread(t + *n, 1, cap - *n, f);
        if (*n < cap) break;
        t = realloc(t, cap *= 2);
    }
    return t && !ferror(f) ? t : NULL;
}

int main(int ac, char **av)
{
    int i = 1, decode = 0;
    if (i < ac && !strcmp(av[i], "-d")) decode = 1, i++;
    if (ac - i > 1) { dprintf(2, "usage: base64 [-d] [fichier]\n"); return 2; }
    FILE *f = i < ac ? fopen(av[i], "r") : stdin;
    if (!f) { perror(av[i]); return 1; }
    size_t n;
    char *t = tout(f, &n);
    if (!t) { perror("base64"); return 1; }
    char *s = malloc(decode ? n + 1 : BASE64_PLACE(n));
    if (!s) { perror("base64"); return 1; }
    if (decode) {
        size_t k = 0;                   /* les fins de ligne et les blancs ne comptent pas */
        for (size_t j = 0; j < n; j++) if (!isspace((unsigned char)t[j])) t[k++] = t[j];
        long r = base64_decode(t, k, s);
        if (r < 0) { dprintf(2, "base64: texte incorrect\n"); return 1; }
        fwrite(s, 1, (size_t)r, stdout);
    } else {
        size_t k = base64_code(t, n, s);
        for (size_t j = 0; j < k; j += LARGEUR) {
            fwrite(s + j, 1, k - j < LARGEUR ? k - j : LARGEUR, stdout);
            putchar('\n');
        }
    }
    return fflush(stdout) ? 1 : 0;
}
