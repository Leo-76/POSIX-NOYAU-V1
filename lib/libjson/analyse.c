/* analyse recursive d'un texte JSON */
#include <json.h>
#include <stdlib.h>
#include <string.h>

struct lecture { const char *p; int profondeur; };

static void blancs(struct lecture *l) { while (*l->p == ' ' || *l->p == '\t' || *l->p == '\n' || *l->p == '\r') l->p++; }

static int quatre(const char *p)
{
    int v = 0;
    for (int i = 0; i < 4; i++) {
        char c = p[i];
        int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (d < 0) return -1;
        v = v * 16 + d;
    }
    return v;
}

static char *utf8(char *s, long c)
{
    if (c < 0x80) *s++ = (char)c;
    else if (c < 0x800) *s++ = (char)(0xC0 | c >> 6), *s++ = (char)(0x80 | (c & 63));
    else if (c < 0x10000) *s++ = (char)(0xE0 | c >> 12), *s++ = (char)(0x80 | (c >> 6 & 63)), *s++ = (char)(0x80 | (c & 63));
    else *s++ = (char)(0xF0 | c >> 18), *s++ = (char)(0x80 | (c >> 12 & 63)), *s++ = (char)(0x80 | (c >> 6 & 63)), *s++ = (char)(0x80 | (c & 63));
    return s;
}

/* le guillemet ouvrant est sous la tete de lecture */
static char *chaine(struct lecture *l)
{
    if (*l->p != '"') return NULL;
    l->p++;
    /* le texte decode n'est jamais plus long que le texte ecrit */
    const char *f = l->p;
    while (*f && *f != '"') f += *f == '\\' && f[1] ? 2 : 1;
    char *r = malloc((size_t)(f - l->p) + 1), *s = r;
    if (!r) return NULL;
    while (*l->p != '"') {
        unsigned char c = (unsigned char)*l->p;
        if (c < 32) goto faux;
        if (c != '\\') { *s++ = *l->p++; continue; }
        const char *simples = "\"\\/bfnrt", *k = l->p[1] ? strchr(simples, l->p[1]) : NULL;
        if (k) { *s++ = "\"\\/\b\f\n\r\t"[k - simples]; l->p += 2; continue; }
        if (l->p[1] != 'u') goto faux;
        long v = quatre(l->p + 2);
        if (v <= 0) goto faux;                  /* \u0000 couperait la chaine : refuse */
        l->p += 6;
        if (v >= 0xD800 && v < 0xDC00) {        /* moitie haute : la basse doit suivre */
            int b = l->p[0] == '\\' && l->p[1] == 'u' ? quatre(l->p + 2) : -1;
            if (b < 0xDC00 || b > 0xDFFF) goto faux;
            v = 0x10000 + ((v - 0xD800) << 10) + (b - 0xDC00);
            l->p += 6;
        } else if (v >= 0xDC00 && v < 0xE000) goto faux;
        s = utf8(s, v);
    }
    l->p++;
    *s = 0;
    return r;
faux:
    free(r);
    return NULL;
}

static int chiffres(struct lecture *l)
{
    int n = 0;
    while (*l->p >= '0' && *l->p <= '9') l->p++, n++;
    return n;
}

static char *nombre(struct lecture *l)
{
    const char *debut = l->p;
    if (*l->p == '-') l->p++;
    if (*l->p == '0') l->p++;
    else if (!chiffres(l)) return NULL;
    if (*l->p == '.') { l->p++; if (!chiffres(l)) return NULL; }
    if (*l->p == 'e' || *l->p == 'E') {
        l->p++;
        if (*l->p == '+' || *l->p == '-') l->p++;
        if (!chiffres(l)) return NULL;
    }
    size_t n = (size_t)(l->p - debut);
    char *r = malloc(n + 1);
    if (r) memcpy(r, debut, n), r[n] = 0;
    return r;
}

static int mot(struct lecture *l, const char *m)
{
    size_t n = strlen(m);
    if (strncmp(l->p, m, n)) return 0;
    l->p += n;
    return 1;
}

static struct json *valeur(struct lecture *l);

/* les elements d'un tableau ou les membres d'un objet, jusqu'a la fermeture */
static int suite(struct lecture *l, struct json *j, char ferme)
{
    struct json **ou = &j->fils;
    l->p++;
    blancs(l);
    if (*l->p == ferme) { l->p++; return 1; }
    for (;;) {
        char *cle = NULL;
        if (ferme == '}') {
            blancs(l);
            if (!(cle = chaine(l))) return 0;
            blancs(l);
            if (*l->p != ':') { free(cle); return 0; }
            l->p++;
        }
        struct json *v = valeur(l);
        if (!v) { free(cle); return 0; }
        v->cle = cle;
        *ou = v;
        ou = &v->suivant;
        blancs(l);
        if (*l->p == ferme) { l->p++; return 1; }
        if (*l->p != ',') return 0;
        l->p++;
    }
}

static struct json *valeur(struct lecture *l)
{
    blancs(l);
    struct json *j = calloc(1, sizeof *j);
    if (!j) return NULL;
    int bon = 0;
    if (*l->p == '{' || *l->p == '[') {
        j->genre = *l->p == '{' ? JSON_OBJET : JSON_TABLEAU;
        if (++l->profondeur <= JSON_PROFONDEUR) bon = suite(l, j, *l->p == '{' ? '}' : ']');
        l->profondeur--;
    } else if (*l->p == '"') {
        j->genre = JSON_CHAINE;
        bon = (j->texte = chaine(l)) != NULL;
    } else if (mot(l, "true")) j->genre = JSON_BOOLEEN, j->vrai = bon = 1;
    else if (mot(l, "false")) j->genre = JSON_BOOLEEN, bon = 1;
    else if (mot(l, "null")) bon = 1;
    else {
        j->genre = JSON_NOMBRE;
        bon = (j->texte = nombre(l)) != NULL;
    }
    if (bon) return j;
    json_libere(j);
    return NULL;
}

struct json *json_analyse(const char *texte, size_t *erreur)
{
    struct lecture l = { texte, 0 };
    struct json *j = valeur(&l);
    if (j) {
        blancs(&l);
        if (*l.p) json_libere(j), j = NULL;
    }
    if (!j && erreur) *erreur = (size_t)(l.p - texte);
    return j;
}
