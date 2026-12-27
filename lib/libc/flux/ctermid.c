char *ctermid(char *d) { static char b[L_ctermid]; return strcpy(d ? d : b, "/dev/tty"); }
