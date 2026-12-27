datum dbm_fetch(DBM *b, datum c)
{
    int i = cherche(b, c);
    return i < 0 ? (datum){ NULL, 0 } : b->p[i].v;
}
