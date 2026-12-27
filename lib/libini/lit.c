/* lecture d'un fichier de reglages */
#include <ini.h>
#include <ctype.h>
#include <string.h>

/* retire les blancs des deux bouts */
static char *rogne(char *s)
{
    while (isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n && isspace((unsigned char)s[n - 1])) s[--n] = 0;
    return s;
}

int ini_lit(FILE *f, int (*rappel)(const char *, const char *, const char *, void *), void *avec)
{
    char l[INI_LIGNE], section[INI_LIGNE] = "";
    int n = 0;
    while (fgets(l, sizeof l, f)) {
        n++;
        if (!strchr(l, '\n') && strlen(l) == sizeof l - 1) return -n;
        char *s = rogne(l);
        if (!*s || *s == '#' || *s == ';') continue;
        if (*s == '[') {
            char *fin = strchr(s, ']');
            if (!fin || fin[1]) return -n;
            *fin = 0;
            strcpy(section, rogne(s + 1));
            continue;
        }
        char *egal = strchr(s, '=');
        if (!egal) return -n;
        *egal = 0;
        char *cle = rogne(s);
        if (!*cle) return -n;
        int r = rappel(section, cle, rogne(egal + 1), avec);
        if (r) return r;
    }
    return 0;
}
