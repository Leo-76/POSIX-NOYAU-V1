chtype termattrs(void)
{
    static const struct { const char *c; chtype a; } t[] = { { "bold", A_BOLD }, { "dim", A_DIM }, { "blink", A_BLINK }, { "invis", A_INVIS }, { "prot", A_PROTECT },
        { "smul", A_UNDERLINE }, { "rev", A_REVERSE }, { "smso", A_STANDOUT }, { "smacs", A_ALTCHARSET } };
    chtype r = 0;
    for (int i = 0; i < 9; i++) if (cap(t[i].c)) r |= t[i].a;
    return r;
}
