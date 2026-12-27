/* ---------- saisie ---------- */
int cbreak(void) { E->du_prog.c_lflag &= ~ICANON; E->du_prog.c_lflag |= ISIG; E->du_prog.c_cc[VMIN] = 1; E->du_prog.c_cc[VTIME] = 0; E->demi = 0; mode(); return OK; }
