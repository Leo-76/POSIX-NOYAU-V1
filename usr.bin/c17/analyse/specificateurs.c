static Type *enumeration(void)
{
    char *nom = NULL;
    if (mot->genre == T_IDENT) { nom = mot->t; avance(); }
    if (!accepte("{")) {
        if (!nom) ERR_MOT(mot, "nom d'enumeration attendu");
        char cle[300]; snprintf(cle, sizeof cle, "enum %.280s", nom);
        Type *t = cherche_tag(cle, 0);
        return t ? t : &t_int;
    }
    long v = 0, negatif = 0;
    while (!accepte("}")) {
        if (mot->genre != T_IDENT) ERR_MOT(mot, "nom d'enumerateur attendu");
        char *n = mot->t;
        avance();
        if (accepte("=")) v = constante_entiere();
        Var *e = declare(n, &t_int);
        if (v < 0) negatif = 1;
        e->enum_ = 1; e->valeur = v++;
        if (!est(mot, "}")) exige(",");
    }
    Type *t = negatif ? &t_int : &t_enum;
    if (nom) { char cle[300]; snprintf(cle, sizeof cle, "enum %.280s", nom); pose_tag(cle, t); }
    return t;
}
enum { S_TYPEDEF = 1, S_STATIC = 2, S_EXTERN = 4, S_FIL = 8 };
static Type *specificateurs(int *stockage)
{
    Type *t = NULL;
    int longs = 0, courts = 0, signe = 0, non_signe = 0, q = 0, atom = 0, cplx = 0, base = 0;   /* base : 1 void, 2 char, 3 int, 4 float, 5 double, 6 bool */
    for (;;) {
        if (accepte_attributs(NULL)) continue;
        if (mot->genre != T_IDENT) break;
        if (accepte("typedef")) { *stockage |= S_TYPEDEF; continue; }
        if (accepte("static")) { *stockage |= S_STATIC; continue; }
        if (accepte("extern")) { *stockage |= S_EXTERN; continue; }
        if (accepte("const")) { q |= Q_CONST; continue; }
        if (accepte("volatile")) { q |= Q_VOLATILE; continue; }
        if (accepte("restrict") || accepte("inline") || accepte("_Noreturn") || accepte("register") || accepte("auto")) continue;
        if (accepte("_Alignas")) { exige("("); if (est_type(mot)) { int s = 0; char *n = NULL; declarateur(specificateurs(&s), &n); } else constante_entiere(); exige(")"); continue; }
        if (accepte("_Thread_local")) { *stockage |= S_FIL; continue; }
        if (accepte("_Atomic")) {
            atom = 1;
            if (accepte("(")) { t = nom_de_type(); exige(")"); }          /* _Atomic(type) */
            continue;
        }
        if (accepte("_Complex")) { cplx = 1; continue; }
        if (accepte("void")) { base = 1; continue; }
        if (accepte("char")) { base = 2; continue; }
        if (accepte("int")) { base = 3; continue; }
        if (accepte("float")) { base = 4; continue; }
        if (accepte("double")) { base = 5; continue; }
        if (accepte("_Bool")) { base = 6; continue; }
        if (accepte("short")) { courts++; continue; }
        if (accepte("long")) { longs++; continue; }
        if (accepte("signed")) { signe = 1; continue; }
        if (accepte("unsigned")) { non_signe = 1; continue; }
        if (!base && !courts && !longs && !signe && !non_signe && !t) {
            if (accepte("struct")) { t = structure(0); continue; }
            if (accepte("union")) { t = structure(1); continue; }
            if (accepte("enum")) { t = enumeration(); continue; }
            if (accepte("__builtin_va_list")) {
                static Type *va;
                if (!va) {
                    Type *s = zalloc(sizeof *s);
                    s->k = K_STRUCT; s->taille = 24; s->align = 8; s->complet = 1;
                    va = tableau(s, 1);
                }
                t = va; continue;
            }
            Var *v = cherche_var(mot->t);
            if (v && v->typedef_) { t = v->type; avance(); continue; }
        }
        break;
    }
    if (!t) {
        if (base == 1) t = &t_void;
        else if (base == 6) t = &t_bool;
        else if (base == 4) t = &t_float;
        else if (base == 5) t = longs ? &t_ldouble : &t_double;
        else if (base == 2) t = non_signe ? &t_uchar : signe ? &t_schar : &t_char;
        else if (courts) t = non_signe ? &t_ushort : &t_short;
        else if (longs > 1) t = non_signe ? &t_ullong : &t_llong;
        else if (longs) t = non_signe ? &t_ulong : &t_long;
        else t = non_signe ? &t_uint : &t_int;        /* "int" implicite : signed, unsigned */
    }
    if (cplx) {          /* _Complex seul vaut double _Complex */
        if (base == 0 && !courts && !signe && !non_signe) t = longs ? &t_ldouble : &t_double;
        if (!reel(t)) ERR_MOT(mot, "_Complex demande float, double ou long double");
        t = complexe_de(t);
    }
    t = qualifie(t, q);
    return atom ? atomique(t, mot) : t;
}
