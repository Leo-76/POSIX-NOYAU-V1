int prefresh(WINDOW *p, int a, int b, int c, int d, int e, int f) { return pnoutrefresh(p, a, b, c, d, e, f) == ERR ? ERR : doupdate(); }
