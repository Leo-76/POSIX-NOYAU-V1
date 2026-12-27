/* expression C de l'en-tete Plural-Forms, sur la variable n */
struct expr { const char *p; unsigned long n; int prof, faux; };
static unsigned long ternaire(struct expr *e);
static void blancs(struct expr *e) { while (*e->p == ' ' || *e->p == '\t') e->p++; }
static unsigned long primaire(struct expr *e)
{
    blancs(e);
    if (e->faux || ++e->prof > 100) { e->faux = 1; return 0; }
    unsigned long v = 0;
    if (*e->p == '!') { e->p++; v = !primaire(e); }
    else if (*e->p == '(') { e->p++; v = ternaire(e); blancs(e); if (*e->p == ')') e->p++; else e->faux = 1; }
    else if (*e->p == 'n') { e->p++; v = e->n; }
    else if (*e->p >= '0' && *e->p <= '9') while (*e->p >= '0' && *e->p <= '9') v = v * 10 + *e->p++ - '0';
    else e->faux = 1;
    e->prof--;
    return v;
}
static unsigned long binaire(struct expr *e, int niveau)
{
    static const char *const ops[][5] = { { "||" }, { "&&" }, { "==", "!=" }, { "<=", ">=", "<", ">" }, { "+", "-" }, { "*", "/", "%" } };
    if (niveau == 6) return primaire(e);
    unsigned long a = binaire(e, niveau + 1);
    for (;;) {
        blancs(e);
        const char *o = NULL;
        for (int k = 0; k < 5 && ops[niveau][k]; k++)
            if (!strncmp(e->p, ops[niveau][k], strlen(ops[niveau][k]))) { o = ops[niveau][k]; break; }
        if (!o || e->faux) return a;
        e->p += strlen(o);
        unsigned long b = binaire(e, niveau + 1);
        switch (*o) {
        case '|': a = a || b; break;
        case '&': a = a && b; break;
        case '=': a = a == b; break;
        case '!': a = a != b; break;
        case '<': a = o[1] ? a <= b : a < b; break;
        case '>': a = o[1] ? a >= b : a > b; break;
        case '+': a += b; break;
        case '-': a -= b; break;
        case '*': a *= b; break;
        default: if (!b) e->faux = 1; else a = *o == '/' ? a / b : a % b;
        }
    }
}
