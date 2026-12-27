int init_pair(short p, short e, short f)
{
    if (p < 1 || p >= 64 || e < 0 || e > 7 || f < 0 || f > 7) return ERR;
    E->paires[p][0] = e; E->paires[p][1] = f;
    if (E->cour) E->cour->clear = 1;
    return OK;
}
