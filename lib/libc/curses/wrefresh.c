int wrefresh(WINDOW *w)
{
    if (w == curscr) E->cour->clear = 1;
    else if (wnoutrefresh(w) == ERR) return ERR;
    return doupdate();
}
