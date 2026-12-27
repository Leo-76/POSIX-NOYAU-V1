int meta(WINDOW *w, bool v) { if (v) E->du_prog.c_iflag &= ~ISTRIP; else E->du_prog.c_iflag |= ISTRIP; mode(); return OK; }
