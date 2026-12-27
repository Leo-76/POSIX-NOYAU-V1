/* motifs * ? [a-z] [!..] [[:classe:]] ; les options sont ignorees */
static int dans_classe(const char *n, size_t l, int c)
{
#define CL(nom, test) if (l == sizeof nom - 1 && !strncmp(n, nom, l)) return (test)
    CL("alpha", isalpha(c)); CL("digit", isdigit(c)); CL("alnum", isalnum(c)); CL("space", isspace(c));
    CL("upper", c >= 'A' && c <= 'Z'); CL("lower", c >= 'a' && c <= 'z'); CL("blank", c == ' ' || c == '\t');
    CL("punct", c > 32 && c < 127 && !isalnum(c)); CL("xdigit", isdigit(c) || ((c | 32) >= 'a' && (c | 32) <= 'f'));
    return 0;
}
/* apres le [ : la position suivant le ] si c appartient (ou non) a l'ensemble ; 0 sinon ; NULL : pas un ensemble */
static const char *ensemble(const char *p, int c, int *dedans)
{
    int non = *p == '!' || *p == '^', vu = 0, premier = 1;
    if (non) p++;
    for (; *p && (*p != ']' || premier); premier = 0) {
        const char *f;
        if (p[0] == '[' && p[1] == ':' && (f = strstr(p + 2, ":]"))) { vu |= dans_classe(p + 2, f - p - 2, c); p = f + 2; }
        else if (p[1] == '-' && p[2] && p[2] != ']') { vu |= c >= (u8)p[0] && c <= (u8)p[2]; p += 3; }
        else vu |= c == (u8)*p++;
    }
    if (*p != ']') return NULL;
    *dedans = vu != non;
    return p + 1;
}
static int correspond_motif(const char *m, const char *s, const char *debut, int opt)
{
    int tete = (opt & FNM_PERIOD) && *s == '.' && (s == debut || ((opt & FNM_PATHNAME) && s[-1] == '/'));
    int barre = (opt & FNM_PATHNAME) && *s == '/';
    if (!*m) return *s != 0;
    if (*m == '*') {
        if (tete) return 1;
        return !correspond_motif(m + 1, s, debut, opt) || (*s && !barre && !correspond_motif(m, s + 1, debut, opt)) ? 0 : 1;
    }
    if (!*s) return 1;
    if (*m == '[') {
        int dedans; const char *f = ensemble(m + 1, (u8)*s, &dedans);
        if (f) return dedans && !tete && !barre ? correspond_motif(f, s + 1, debut, opt) : 1;
    }
    if (*m == '?') return tete || barre ? 1 : correspond_motif(m + 1, s + 1, debut, opt);
    if (*m == '\\' && m[1] && !(opt & FNM_NOESCAPE)) m++;
    return *m == *s ? correspond_motif(m + 1, s + 1, debut, opt) : 1;
}
int fnmatch(const char *m, const char *s, int opt) { return correspond_motif(m, s, s, opt); }
