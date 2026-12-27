#define AVEC(appel) va_list ap; va_start(ap, f); int r = appel(w_, f, ap); va_end(ap); return r
int printw(const char *f, ...) { WINDOW *w_ = stdscr; AVEC(vw_printw); }
