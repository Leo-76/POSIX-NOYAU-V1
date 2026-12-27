static int un_car(int c) { char x = c; return write(cur_term ? cur_term->fd : 1, &x, 1) == 1 ? c : -1; }
int putp(const char *s) { fflush(stdout); return tputs(s, 1, un_car); }
