int ripoffline(int l, int (*f)(WINDOW *, int))
{
    if (nretirees == 5 || !l) return ERR;
    retirees[nretirees].ligne = l; retirees[nretirees++].f = f;
    return OK;
}
