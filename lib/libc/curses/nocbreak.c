int nocbreak(void) { E->du_prog.c_lflag |= ICANON; E->demi = 0; mode(); return OK; }
