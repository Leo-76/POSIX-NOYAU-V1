static int nombre(struct analyse *a) { if (!isdigit(*a->p)) return -1; int v = 0; while (isdigit(*a->p)) { v = v * 10 + *a->p++ - '0'; if (v > 255) a->erreur = REG_BADBR; } return v; }
static struct nd *branche(struct analyse *a, int profondeur)
{
    struct nd *tete = NULL, **fin = &tete;
    int debut = 1;
    while (!a->erreur && !fin_branche(a, profondeur)) {
        struct nd *n = atome(a, profondeur, debut);
        if (!n) break;
        debut = n->type == N_DEBUT;
        while (!a->erreur && n->type != N_DEBUT) {
            int min, max;
            if (*a->p == '*') a->p++, min = 0, max = -1;
            else if (a->ere && *a->p == '+') a->p++, min = 1, max = -1;
            else if (a->ere && *a->p == '?') a->p++, min = 0, max = 1;
            else if (a->ere ? *a->p == '{' : a->p[0] == '\\' && a->p[1] == '{') {
                a->p += a->ere ? 1 : 2;
                min = max = nombre(a);
                if (min < 0) { a->erreur = REG_BADBR; break; }
                if (*a->p == ',') { a->p++; max = nombre(a); }
                if (!a->ere) { if (*a->p == '\\') a->p++; else a->erreur = REG_EBRACE; }
                if (*a->p != '}') { a->erreur = REG_EBRACE; break; }
                a->p++;
                if (max >= 0 && max < min) { a->erreur = REG_BADBR; break; }
            } else break;
            struct nd *r = nouveau(a, N_REPETE);
            if (!r) return tete;
            r->fils = n; r->min = min; r->max = max; n = r;
        }
        *fin = n; fin = &n->suiv;
    }
    return tete;
}
