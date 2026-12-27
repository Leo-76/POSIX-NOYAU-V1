int cfsetispeed(struct termios *t, speed_t v) { t->c_ispeed = v; return 0; }
