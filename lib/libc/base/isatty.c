int isatty(int f) { struct termios t; return tcgetattr(f, &t) == 0; }
