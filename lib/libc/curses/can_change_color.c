int can_change_color(void) { return tigetflag("ccc") == 1 && cap("initc"); }
