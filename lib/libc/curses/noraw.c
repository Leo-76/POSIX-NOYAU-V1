int noraw(void) { E->du_prog.c_lflag |= ISIG | ICANON; E->du_prog.c_iflag |= E->du_shell.c_iflag & IXON; mode(); return OK; }
