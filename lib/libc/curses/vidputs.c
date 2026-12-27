static void colle(attr_t a, short p, int (*f)(int))
{
    int c = E->couleurs;
    ecrivain = f;
    if (!(a & A_ALTCHARSET)) ecrit_cap("rmacs", -1);
    pose_attributs((a & A_ATTRIBUTES & ~A_COLOR) | COLOR_PAIR(p));
    E->couleurs = c;
}
static int sur_la_sortie(int c) { char x = c; return write(cur_term ? cur_term->fd : 1, &x, 1) == 1 ? c : -1; }
int vidputs(chtype a, int (*f)(int)) { colle(a, PAIR_NUMBER(a), f); return OK; }
