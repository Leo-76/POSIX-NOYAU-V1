int reset_shell_mode(void) { return tcsetattr(E->e, TCSADRAIN, &E->du_shell) ? ERR : OK; }
