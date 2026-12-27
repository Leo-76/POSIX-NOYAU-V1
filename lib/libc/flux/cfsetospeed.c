int cfsetospeed(struct termios *t, speed_t v) { t->c_ospeed = v; return 0; }
