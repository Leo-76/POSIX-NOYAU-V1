int reset_prog_mode(void) { return tcsetattr(E->e, TCSADRAIN, &E->du_prog) ? ERR : OK; }
