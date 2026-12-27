WINDOW *initscr(void)
{
    const char *t = getenv("TERM");
    E = &unique;
    if (prepare(NULL, NULL, NULL) != OK) { dprintf(2, "curses : terminal %s inconnu ou incapable de placer le curseur\n", t ? t : "?"); exit(1); }
    return stdscr;
}
