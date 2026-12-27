int def_shell_mode(void) { return tcgetattr(E->e, &E->du_shell) ? ERR : OK; }
