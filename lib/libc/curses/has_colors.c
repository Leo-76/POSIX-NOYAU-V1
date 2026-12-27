/* ---------- couleurs ---------- */
int has_colors(void) { return tigetnum("colors") > 0 && (cap("setaf") || cap("setf")); }
