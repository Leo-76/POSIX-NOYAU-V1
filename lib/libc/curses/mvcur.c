int mvcur(int oy, int ox, int ny, int nx)
{
    if (ny < 0 || nx < 0 || !cap("cup")) return ERR;
    envoie2("cup", ny, nx); vide_sortie(); E->pos_y = -1;
    return OK;
}
