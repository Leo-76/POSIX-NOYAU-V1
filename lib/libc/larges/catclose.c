int catclose(nl_catd c) { (void)c; errno = EBADF; return -1; }
