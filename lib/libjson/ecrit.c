/* ecriture d'un arbre en JSON */
#include <json.h>

static void chaine(const char *s, FILE *f)
{
    fputc('"', f);
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') fprintf(f, "\\%c", c);
        else if (c == '\n') fputs("\\n", f);
        else if (c == '\t') fputs("\\t", f);
        else if (c == '\r') fputs("\\r", f);
        else if (c < 32) fprintf(f, "\\u%04x", c);
        else fputc(c, f);
    }
    fputc('"', f);
}

static void ligne(FILE *f, int retrait, int niveau)
{
    if (!retrait) return;
    fputc('\n', f);
    for (int i = 0; i < retrait * niveau; i++) fputc(' ', f);
}

static void ecrit(const struct json *j, FILE *f, int retrait, int niveau)
{
    switch (j->genre) {
    case JSON_NUL: fputs("null", f); break;
    case JSON_BOOLEEN: fputs(j->vrai ? "true" : "false", f); break;
    case JSON_NOMBRE: fputs(j->texte, f); break;
    case JSON_CHAINE: chaine(j->texte, f); break;
    default: {
        fputc(j->genre == JSON_OBJET ? '{' : '[', f);
        for (const struct json *e = j->fils; e; e = e->suivant) {
            ligne(f, retrait, niveau + 1);
            if (j->genre == JSON_OBJET) chaine(e->cle, f), fputs(retrait ? ": " : ":", f);
            ecrit(e, f, retrait, niveau + 1);
            if (e->suivant) fputc(',', f);
        }
        if (j->fils) ligne(f, retrait, niveau);
        fputc(j->genre == JSON_OBJET ? '}' : ']', f);
    }
    }
}

void json_ecrit(const struct json *j, FILE *f, int retrait) { ecrit(j, f, retrait, 0); }
