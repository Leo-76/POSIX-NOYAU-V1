/* ---------- divers ---------- */
int curs_set(int v)
{
    int a = E->visible;
    if (v < 0 || v > 2) return ERR;
    const char *n = !v ? "civis" : v == 2 && cap("cvvis") ? "cvvis" : "cnorm";
    if (!cap(n)) return ERR;
    E->visible = v; envoie(n); vide_sortie();
    return a;
}
