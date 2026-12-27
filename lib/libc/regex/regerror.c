size_t regerror(int e, const regex_t *r, char *d, size_t n)
{
    static const char *const m[] = { "ok", "aucune correspondance", "motif incorrect", "element de classement inconnu", "classe inconnue",
        "echappement final", "reference incorrecte", "crochet non ferme", "parenthese non fermee", "accolade non fermee", "bornes incorrectes",
        "intervalle incorrect", "plus de memoire", "repetition sans objet" };
    const char *s = e >= 0 && e < 14 ? m[e] : "erreur";
    if (n) snprintf(d, n, "%s", s);
    return strlen(s) + 1;
}
