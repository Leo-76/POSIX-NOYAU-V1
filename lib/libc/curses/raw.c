int raw(void) { cbreak(); E->du_prog.c_lflag &= ~ISIG; E->du_prog.c_iflag &= ~IXON; mode(); return OK; }
