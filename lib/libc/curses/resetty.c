int resetty(void) { return tcsetattr(E->e, TCSADRAIN, &E->garde) ? ERR : OK; }
