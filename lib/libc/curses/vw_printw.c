/* ---------- formats ---------- */
int vw_printw(WINDOW *w, const char *f, va_list ap) { char b[2048]; vsnprintf(b, sizeof b, f, ap); return waddstr(w, b); }
