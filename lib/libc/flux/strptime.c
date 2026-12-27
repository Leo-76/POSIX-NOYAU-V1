/* lecture d'une date ; les noms en anglais, comme strftime (locale C) */
static int nombre_borne(const char **s, int min, int max, int largeur, int *v)
{
    int n = 0, k = 0;
    while (isspace(**s)) (*s)++;
    while (k < largeur && isdigit(**s)) n = n * 10 + *(*s)++ - '0', k++;
    if (!k || n < min || n > max) return 0;
    *v = n;
    return 1;
}
static int un_nom(const char **s, const char *const *noms, int nb, int *v)
{
    for (int i = 0; i < nb; i++) {
        size_t l = strlen(noms[i]), k = 0;
        while (k < l && tolower((unsigned char)(*s)[k]) == tolower((unsigned char)noms[i][k])) k++;
        if (k == l) { *s += l; *v = i; return 1; }
        if (k >= 3) { *s += 3; *v = i; return 1; }
    }
    return 0;
}
char *strptime(const char *s, const char *f, struct tm *t)
{
    int siecle = -1, an2 = -1, h12 = -1, pm = -1, v;
    for (; *f; f++) {
        if (isspace(*f)) { while (isspace(*s)) s++; continue; }
        if (*f != '%') { if (*s++ != *f) return NULL; continue; }
        f++;
        if (*f == 'E' || *f == 'O') f++;
        const char *compose = NULL;
        switch (*f) {
        case 'a': case 'A': if (!un_nom(&s, jours, 7, &t->tm_wday)) return NULL; break;
        case 'b': case 'B': case 'h': if (!un_nom(&s, mois, 12, &t->tm_mon)) return NULL; break;
        case 'd': case 'e': if (!nombre_borne(&s, 1, 31, 2, &t->tm_mday)) return NULL; break;
        case 'H': if (!nombre_borne(&s, 0, 23, 2, &t->tm_hour)) return NULL; break;
        case 'I': if (!nombre_borne(&s, 1, 12, 2, &h12)) return NULL; break;
        case 'M': if (!nombre_borne(&s, 0, 59, 2, &t->tm_min)) return NULL; break;
        case 'S': if (!nombre_borne(&s, 0, 60, 2, &t->tm_sec)) return NULL; break;
        case 'm': if (!nombre_borne(&s, 1, 12, 2, &v)) return NULL; t->tm_mon = v - 1; break;
        case 'j': if (!nombre_borne(&s, 1, 366, 3, &v)) return NULL; t->tm_yday = v - 1; break;
        case 'y': if (!nombre_borne(&s, 0, 99, 2, &an2)) return NULL; break;
        case 'C': if (!nombre_borne(&s, 0, 99, 2, &siecle)) return NULL; break;
        case 'Y': if (!nombre_borne(&s, 0, 9999, 4, &v)) return NULL; t->tm_year = v - 1900; break;
        case 'U': case 'W': if (!nombre_borne(&s, 0, 53, 2, &v)) return NULL; break;
        case 'w': if (!nombre_borne(&s, 0, 6, 1, &t->tm_wday)) return NULL; break;
        case 'p': { static const char *const ap[] = { "AM", "PM" }; while (isspace(*s)) s++; if (!un_nom(&s, ap, 2, &pm)) return NULL; break; }
        case 'n': case 't': while (isspace(*s)) s++; break;
        case '%': if (*s++ != '%') return NULL; break;
        case 'D': case 'x': compose = "%m/%d/%y"; break;
        case 'R': compose = "%H:%M"; break;
        case 'T': case 'X': compose = "%H:%M:%S"; break;
        case 'r': compose = "%I:%M:%S %p"; break;
        case 'c': compose = "%a %b %d %H:%M:%S %Y"; break;
        case 'F': compose = "%Y-%m-%d"; break;
        default: return NULL;
        }
        if (compose && !(s = strptime(s, compose, t))) return NULL;
    }
    if (siecle >= 0) t->tm_year = siecle * 100 + (an2 >= 0 ? an2 : 0) - 1900;
    else if (an2 >= 0) t->tm_year = an2 < 69 ? an2 + 100 : an2;
    if (h12 >= 0) t->tm_hour = h12 % 12 + (pm == 1 ? 12 : 0);
    else if (pm == 1 && t->tm_hour < 12) t->tm_hour += 12;
    return (char *)s;
}
