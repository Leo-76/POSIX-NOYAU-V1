int endwin(void)
{
    if (E->fini) return ERR;
    attributs(0); place(E->lignes - 1, 0); envoie("cnorm"); envoie("rmcup");
    if (!cap("rmcup")) envoie("el");
    vide_sortie();
    tcsetattr(E->e, TCSADRAIN, &E->du_shell);
    E->fini = 1; E->pos_y = -1;
    return OK;
}
