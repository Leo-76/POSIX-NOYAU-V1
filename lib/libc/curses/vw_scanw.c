int vw_scanw(WINDOW *w, const char *f, va_list ap) { char b[1024]; if (wgetnstr(w, b, sizeof b - 1) == ERR) return ERR; return vsscanf(b, f, ap); }
