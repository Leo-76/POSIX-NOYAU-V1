void delscreen(SCREEN *s)
{
    if (!s) return;
    if (s->std) delwin(s->std);
    if (s->voulu) delwin(s->voulu);
    if (s->cour) delwin(s->cour);
    if (s == E) stdscr = curscr = NULL;
    if (s != &unique) { if (s == E) E = &unique; free(s); }
    else s->std = s->voulu = s->cour = NULL;
}
